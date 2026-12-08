#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


struct connection{
    int fd;
    struct sockaddr_in from;
    pthread_t tid;
};


static void *treat(void* arg){
    struct connection * conn = arg;

    // printf("[sv] Client is now handled by thread: %lu\n", conn->tid);
    // printf("[debug] Connection info: %d\n", conn->fd);

    while(1){

        char msg[256];
        memset(msg, 0, sizeof(msg));
        int client = conn->fd;
        ssize_t n = read(client, &msg, sizeof(msg)-1);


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
        
        msg[n] = '\0';
        printf("[sv] Got message: %s", msg);
    }
}


int main(int argc, char* argv){

    struct sockaddr_in server;

    int sd;
    const int PORT = 5000;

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