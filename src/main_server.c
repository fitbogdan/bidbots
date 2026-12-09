#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <signal.h>
#include "netio.h"

enum role { NONE, ROBOT, ORDER, VISUAL };
 
struct connection{
    int fd;
    struct sockaddr_in from;
    pthread_t tid;
    enum role role;
};

static int next_order_id = 0;

static pthread_mutex_t order_lock = PTHREAD_MUTEX_INITIALIZER;


// PLACEHOLDER for database or faster, dynamic datatype like a hash map
static char* products[] = {"surfboard", "laptop", "phone"};
static int nr_products = 3;


void lower_string(char* string){
    int n = strlen(string);
    for(int i = 0; i < n; i++){
        string[i] = tolower(string[i]);
    }
}

int is_command(char* buf, char* cmd){
    ssize_t cmd_ln = strlen(cmd);

    return strncmp(buf, cmd, cmd_ln) == 0 && (buf[cmd_ln] == '\0' || buf[cmd_ln] == ' ');
}

void reply(int fd, const char *text){
    char msg[1100];
    snprintf(msg, sizeof msg, "%s\n", text);
    write_all(fd, msg, strlen(msg));
}




void handle_robot(int fd, char* cmd){
    char msg[256];

    //while(read_line(....))
    if(is_command(cmd, "heartbeat")){
        //heartbeat <battery> <x,y>
        int battery, x, y;
        if(sscanf(cmd, "heartbeat %d %d,%d", &battery, &x, &y) != 3 || battery < 0 || battery > 100){
            reply(fd, "ERR BAD_ARGS");
            return;
        }
        snprintf(msg, sizeof msg, "OK HEARTBEAT %d %d,%d", battery, x, y);
        reply(fd, msg);
    }
    else if(is_command(cmd, "bid")){

        // bid <auction_id> <cost> <x,y>

        int auction_id, cost, x, y;

        if(sscanf(cmd, "bid %d %d %d,%d", &auction_id, &cost, &x, &y) != 4){
            reply(fd, "ERR BAD_ARGS");
            return;
        }

        snprintf(msg, sizeof msg, "OK BID %d %d %d,%d", auction_id, cost, x, y);
        reply(fd, msg);
    }
    else if(is_command(cmd, "reserve")){
        // reserver <x,y,t> <x,y,t> ...

        char *p = cmd + strlen("reserve");

        int x, y, t, used, count = 0;

        while(sscanf(p, " %d,%d,%d%n", &x, &y, &t, &used) == 3){
            count++;
            p += used;
        }

        if(count == 0){
            reply(fd, "ERR BAD_ARGS");
            return;
        }

        snprintf(msg, sizeof msg, "OK RESERVE %d", count);

        reply(fd, msg);
    }

    else if(is_command(cmd, "picked_up")){

        // picked_up <auction_id>
        // Arrived at the shelf

        int auction_id;
        if(sscanf(cmd, "picked_up %d", &auction_id) != 1){
            reply(fd, "ERR BAD_ARGS");
            return;
        }

        snprintf(msg, sizeof msg, "OK PICKED_UP %d", auction_id);
        reply(fd, msg);

    }

    else if(is_command(cmd, "delivered")){

        // delivered <auction_id>

        int auction_id;

        if(sscanf(cmd, "delivered %d", &auction_id) != 1){
            reply(fd, "ERR BAD_ARGS");
            return;
        }

        snprintf(msg, sizeof msg, "OK DELIVERED %d", auction_id);
        reply(fd, msg);
    }
    else{
        reply(fd, "ERR UNKNOWN_COMMAND");
    }

}

void handle_order(int fd, char* cmd){
    char msg[256];

    if(is_command(cmd, "place")){
        // place <product_name> <destination_x, destination_y>
        char product[64];
        int dest_x, dest_y;

        if(sscanf(cmd, "place %63s %d,%d", product, &dest_x, &dest_y) != 3){
            reply(fd, "ERR BAD_ARGS");
            return;
        }

        lower_string(product);

        int found = 0;
        for(int i = 0; i < nr_products; i++){
            if(strcmp(products[i], product) == 0){
                found = 1;
                break;
            }
        }

        if(found == 0){
            reply(fd, "ERR PRODUCT_NOT_FOUND");
            return;
        }




        int order_id = 0;
        pthread_mutex_lock(&order_lock);
        order_id = next_order_id;
        next_order_id++;
        pthread_mutex_unlock(&order_lock);


        snprintf(msg, sizeof msg, "OK PLACE %d", order_id);

        reply(fd, msg);

    }
    else{
        reply(fd, "ERR UNKNOWN_COMMAND");
    }
}

void handle_visual(int fd, char *line){
    if(is_command(line, "subscribe")){
        // SUBSCRIBE
        reply(fd, "OK SUBSCRIBE");

        //Server will keep updating it with information about the robots
    }
    else{
        reply(fd, "ERR UNKNOWN_COMMAND");
    }
}


// Functio with which the thread treats the incoming messages
static void *treat(void* arg){
    struct connection * conn = arg;

    //Buffer we read data into
    char buf[1024];
    //Lenght of what is in the buffer
    ssize_t len = 0;
    int quit = 0;


    while(quit == 0){
        int client = conn->fd;

        char out[1024];

        if(len == sizeof buf){
            printf("[sv] Line too long, dropping client\n");
            break;
        }

        ssize_t n = read(client, buf+len, sizeof buf - len);

        if(n < 0){
            perror("[sv] Error on read:");
            // return (void *) errno;
            break;
        }
        if(n == 0){
            printf("[sv] Client disconnected\n");
            break;
        }

        len+=n;

        //Read until we have read a full line, terminated by \n
        while (read_line(client,out,buf,&len) && quit == 0){
            lower_string(out);


            if(strcmp(out, "quit") == 0){
                printf("[sv] Detected Quit\n");

                reply(client, "OK QUITTING");
                quit = 1;
                break;
            }

            else if(conn->role == NONE){
                if(strcmp(out, "hello robot") == 0){
                    //Robot client not user facing
                    printf("[sv] Detected Robot Client\n");

                    reply(client, "OK");

                    conn->role = ROBOT;
                }

                else if(strcmp(out, "hello order") == 0){
                    printf("[sv] Detected Order Client\n");
                    
                    reply(client, "OK");

                    conn->role = ORDER;
                }
                else if(strcmp(out, "hello visual") == 0){
                    //Visual client is not user facing, no need to send anything.
                    printf("[sv] Detected Visual Client\n");

                    reply(client, "OK");

                    conn->role = VISUAL;
                }
                else if(is_command(out, "hello")){
                    reply(client, "ERR BAD_ARGS");
                }
                else{
                    reply(client, "ERR NO_HELLO");
                }
            }
            else{
                if(conn->role == ROBOT){
                    handle_robot(client, out);
                }
                else if(conn->role == ORDER){
                    handle_order(client, out);
                }
                else if(conn->role == VISUAL){
                    handle_visual(client, out);
                }
                // There are no other roles
            } 
        }
    }

    close(conn->fd);
    free(conn);
    return NULL;
}


int main(int argc, char* argv[]){

    struct sockaddr_in server;

    int sd;
    int PORT = 1069;

    if(argc == 2){
	PORT = atoi(argv[1]);
    }

    // Writing to a socket the client already closed raises SIGPIPE, which
    // would kill the whole server. Ignore it; write() returns -1/EPIPE instead.
    signal(SIGPIPE, SIG_IGN);

    if((sd = socket(AF_INET, SOCK_STREAM, 0) ) == -1 ){
        perror("[sv] Error on socket creation");
        return errno;
    }

    int turn_on = 1;
    if ( setsockopt(sd,SOL_SOCKET,SO_REUSEADDR,&turn_on, sizeof(turn_on)) == -1 ){
        perror("[sv] Error on setsockopt");
        return errno;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;

    // Any adress is accepted currently
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(PORT);

    if(bind(sd, (struct sockaddr *) &server, sizeof(struct sockaddr)) == -1){
        perror("[sv] Error on binding the socket");
        return errno;
    }

    if(listen(sd, 100) == -1){
        perror("[sv] Error on listen");
        return errno;
    }

    
    while(1){
        // printf("Got in while\n");
        
        struct connection *c = malloc(sizeof *c);
        c->fd = 0;
        c->role = NONE;
        memset(&c->from, 0, sizeof c->from);


        socklen_t len = sizeof(c->from);
        c->fd = accept(sd, (struct sockaddr *) &c->from, &len);
        if(c->fd == -1){
            perror("[sv] Error on accept");
            free(c);
            continue;
        }
        
        // char buf[256] = "asdhkajhsdkajhsajsdhhagdshjagdjhsga";
        // read_line(c->fd,buf, sizeof buf);

        // printf("[debug] Accepted connection on fd = %d\n", c->fd);


        printf("[sv] Accepted connection\n");


        int err = pthread_create(&c->tid, NULL, treat, c);
        if(err != 0){
            fprintf(stderr, "[sv] Error on creating thread: %s\n", strerror(err));
            close(c->fd);
            free(c);
            continue;
        }

        pthread_detach(c->tid);

        // Move to treat function:
    }




    return 0;
}
