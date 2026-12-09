#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "netio.h"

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

    char buf[1024];
    ssize_t len = 0;

    while(1){
            
        char msg[256];
        int len_msg = read(0, msg, sizeof(msg) - 1);

        if(len_msg <= 0){
            perror("");
            return errno;
        }
        msg[len_msg] =  '\0';

        if(write(sd, msg, len_msg) != len_msg){
            perror("[cl] Write");
            return errno;
        }

        char out[1024];
        int got = 0;
        while(!got){
            if(len == sizeof buf){
                printf("[cl] Server line too long\n");
                return 1;
            }

            ssize_t n = read(sd, buf+len, sizeof buf-len);
            if(n <= 0){
                printf("[cl] Server closed connection\n");
                return 0;
            }

            len+=n;

            while(read_line(sd,out,buf,&len)){
                printf("< %s\n", out);
                got = 1;

                if(strcmp(out, "OK QUITTING") == 0){
                    close(sd);
                    return 0;
                }
            }
        }


    }
    
    return 0;
}