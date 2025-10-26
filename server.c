#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <time.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/select.h>
#include <stdlib.h>

#define Port "3490"
#define Buffer_size 100
#define MaxClients 10

void *get_in_addr(struct sockaddr *sa){
    if(sa->sa_family == AF_INET){
        return &(((struct sockaddr_in*)sa)->sin_addr);
    }
    return &(((struct sockaddr_in6 *)sa)->sin6_addr);
}

int main(){
    int sockfd, newfd;
    struct addrinfo hints,  *serverinfo, *p;
    struct sockaddr_storage client_addr;
    fd_set master_fds, read_fds;
    int fd_max;
    int client_sockets[MaxClients];

    socklen_t sin_size;
    ssize_t bytes_read;
    char buffer[Buffer_size];
    struct sigaction sa;
    int yes = 1;
    char s[INET6_ADDRSTRLEN];
    int rv;

    for(int i = 0; i < MaxClients; i++){
        client_sockets[i] = -1;
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if((rv = getaddrinfo(NULL, Port, &hints, &serverinfo)) != 0){
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
        exit(1);
    }

    for(p = serverinfo; p != NULL; p = p->ai_next){
        if((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1){
            perror("server:socket");
            continue;
        }

        if(setsockopt(sockfd,SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1){
            perror("setsockopt");
            exit(1);
        }

        if(bind(sockfd, p->ai_addr, p->ai_addrlen) == -1){
            close(sockfd);
            perror("server: bind");
            continue;
        }
        break;

    }

    if(p == NULL){
        fprintf(stderr, "server: failed to bind\n");
        freeaddrinfo(serverinfo);
        exit(1);
    }
    
    freeaddrinfo(serverinfo);

    if(listen(sockfd, 10) == -1){
        perror("listen");
        close(sockfd);
        exit(1);
    }

    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if(sigaction(SIGCHLD, &sa, NULL) == -1){
        perror("sigaction");
    }

    printf("Server listening on port %s\n", Port);
    
    FD_ZERO(&master_fds);
    FD_ZERO(&read_fds);

    FD_SET(sockfd, &master_fds);
    fd_max = sockfd;

    while(1){
        read_fds = master_fds;
        int activity = select(fd_max + 1, &read_fds, NULL, NULL, NULL);

        if(activity == -1){
            perror("select");
            exit(1);
        }

        for(int i = 0; i <= fd_max; i++){
            if(FD_ISSET(i, &read_fds)){

                if(i == sockfd){

                    sin_size = sizeof(client_addr);
                    newfd = accept(sockfd, (struct sockaddr *)&client_addr, &sin_size);

                    if(newfd == -1){
                        perror("accept");
                    }else{
                        FD_SET(newfd, &master_fds);
                        if(newfd > fd_max){
                            fd_max = newfd;
                        }
                    
                        for(int j = 0; j < MaxClients; j++){
                            if(client_sockets[j] == -1){
                                client_sockets[j] = newfd;
                                break;
                            }
                        }
                        inet_ntop(client_addr.ss_family, 
                                  get_in_addr((struct sockaddr *)&client_addr),
                                  s, sizeof s);
                        printf("New client connected: %s (socket %d)\n", s, newfd);
                    }
                }else{
                    bytes_read = recv(i, buffer, Buffer_size - 1, 0);

                    if(bytes_read <= 0){
                        if(bytes_read == 0){
                            printf("Client %d disconnected\n",i);
                        }else{
                            perror("recv");
                        }
                    

                        close(i);
                        FD_CLR(i, &master_fds);

                        for(int j = 0; j < MaxClients; j++){
                            if(client_sockets[j] == i){
                                client_sockets[j] = -1;
                                break;
                            }
                        }
                    }else {
                        buffer[bytes_read] = '\0';
                        printf("Received from client %d: %s",i,buffer);
                        if(send(i,buffer,bytes_read, 0) == -1){
                            perror("send");
                        }
                    }
                }
            }
        }
    }
    close(sockfd);
    return 0;
}