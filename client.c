#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#define Port "3490"
#define MAXDATASIZE 100

void *get_in_addr(struct sockaddr *sa){
    if(sa->sa_family == AF_INET){
        return &(((struct sockaddr_in *)sa)->sin_addr);
    }
    return &(((struct sockaddr_in6 *)sa)->sin6_addr);
}

int main(int argc, char* argv[]){
    int sockfd, numbytes;
    char buffer[MAXDATASIZE];
    struct addrinfo hints, *serverinfo, *p;
    int rv ;
    char s[INET6_ADDRSTRLEN];
    if(argc != 2){
        fprintf(stderr, "usage: client hostname\n");
        exit(1);
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = 0;

    if((rv = getaddrinfo(argv[1], Port, &hints, &serverinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
        return 1;
    }

    for(p = serverinfo; p != NULL; p = p->ai_next){
        if((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1){
            perror("client : socket");
            continue;
        }

        if(connect(sockfd, p->ai_addr, p->ai_addrlen) == -1){
            close(sockfd);
            perror("client: connect");
            continue;
        }
        break;
    }

    if(p == NULL){
        fprintf(stderr, "client: falied to connect");
        return 2;
    }
    inet_ntop(p->ai_family, get_in_addr((struct sockaddr *)p->ai_addr), s, sizeof s);
    printf("client: connecting to %s\n", s);
    freeaddrinfo(serverinfo);

    while(1){
        printf("Enter your message:\n");
        if(fgets(buffer, MAXDATASIZE, stdin) == NULL){
            break;
        }
        
        // size_t len = strlen(buffer);
        // if (len > 0 && buffer[len-1] == '\n') {
        //     buffer[len-1] = '\0';
        // }
        
        if(send(sockfd, buffer, strlen(buffer), 0) == -1){
            perror("send");
            break;
        }

        if((numbytes = recv(sockfd, buffer, MAXDATASIZE - 1, 0)) == -1){
            perror("recv");
            break;
        }

        buffer[numbytes] = '\0';
    }

    close(sockfd);
    return 0;
}
