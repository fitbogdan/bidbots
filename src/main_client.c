#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>


int main(int argc, char* argv[]){

    
    if(argc != 3){
        printf("[cl] Error - Wrong Usage, add params:\n %s <server_adress> <port>\n", argv[0]);
        return -1;
    }
    
    struct sockaddr_in server;
    int sd;
    
    if((sd = socket(AF_INET,SOCK_STREAM, 0)) == -1){
        perror("[cl] Error on creating socket");
        return errno;
    }


    memset(&server, 0, sizeof(server));

    int port = atoi(argv[2]);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(argv[1]);
    server.sin_port = htons(port);


    if(connect(sd, (struct sockaddr *) &server, sizeof(struct sockaddr)) == -1){
        printf("[cl] Error on connecting to server, adress: %s", argv[1]);
        perror("Error:") ;
        return errno;
    }
    while(1){

        printf("[cl] Send your message!\n");
        
        char msg[256];
        int len = read(0, msg, sizeof(msg));

        if(len <= 0){
            perror("");
            return errno;
        }
        msg[len] =  '\0';
        // printf("%d\n", len);
        // strcpy(msg+len, "Hey\n");

        // printf("[cl debug] Your message: %s\n", msg);
    
        if(write(sd, &msg, len) != len){
            perror("");
            return errno;
        }
    }
    
    return 0;
}