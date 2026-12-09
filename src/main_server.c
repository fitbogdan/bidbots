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

struct connection{
    int fd;
    struct sockaddr_in from;
    pthread_t tid;
};


void lower_string(char* string){
    int n = strlen(string);
    for(int i = 0; i < n; i++){
        string[i] = tolower(string[i]);
    }
}

// Functio with which the thread treats the incoming messages
static void *treat(void* arg){
    struct connection * conn = arg;

    // printf("[sv] Client is now handled by thread: %lu\n", conn->tid);
    // printf("[debug] Connection info: %d\n", conn->fd);

    //Buffer we read data into
    char buf[1024];

    //Lenght of what is in the buffer
    ssize_t len = 0;

    while(1){
        int client = conn->fd;

        char out[1024];

        if(len == sizeof buf){
            printf("[sv] Line too long, dropping client\n");
            break;
        }

        ssize_t n = read(client, buf+len, sizeof buf - len);

        if(n < 0){
            printf("[sv] Error on read:\n");
            perror("");
            // return (void *) errno;
            break;
        }
        if(n == 0){
            printf("[sv] Client disconnected\n");
            break;
        }

        len+=n;

        while (read_line(client,out,buf,&len)){
            lower_string(out);

            if(strcmp(out, "hello robot") == 0){
                //Robot client not user facing
                printf("[sv] Detected Robot Client\n");

                char* msg = "OK\n";
                write(client, msg, strlen(msg));
            }

            else if(strcmp(out, "hello order") == 0){
                printf("[sv] Detected Order Client\n");
                
                char* msg = "Welcome, in order to check what commands you can run, send \'?\'\n";
                write(client, msg, strlen(msg));
            }
            else if(strcmp(out, "hello visual") == 0){
                //Visual client is not user facing, no need to send anything.
                printf("[sv] Detected Visual Client\n");

                char* msg = "OK\n";
                write(client, msg, strlen(msg));
            }
            else{
                char* msg = "Unknown initialise command, use: HELLO <robot|order|visual>\n";
                write(client, msg, strlen(msg));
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
    const int PORT = 5000;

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
        memset(&c->from, 0, sizeof c->from);


        int len = sizeof(c->from);
        c->fd = accept(sd, (struct sockaddr *) &c->from, &len);
        if(c->fd == -1){
            perror("[sv] Error on accept");
            return errno;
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