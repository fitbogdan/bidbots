#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>


int main(int argc, char* argv){

    struct sockaddr_in server;
    struct sockaddr_in from;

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
    memset(&from, 0, sizeof(from));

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
        printf("Got in while\n");
        int client = 0;
        struct sockaddr_in from;
        int len = sizeof(from);

        if((client = accept(sd, (struct sockaddr *) &from, &len)) == -1){
            perror("[sv] Error on accept");
            return errno;
        }

        printf("[sv] Accepted connection");
        fflush(stdout);

        while(1){
            

            

            char msg[256];
            memset(msg, 0, sizeof(msg));
            fflush(stdout);
            ssize_t n = read(client, &msg, sizeof(msg)-1);
            
            if(n < 0){
                perror("");
                return errno;
            }
            
            
            if(n == 0){
                printf("[sv] Client disconnected\n");
                break;
            }
            
            msg[n] = '\0';
            printf("[sv] Got message: %s", msg);
        }
    }




    return 0;
}