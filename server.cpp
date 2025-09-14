#include <sys/types.h>
#include <sys/fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>
#include <time.h>
#include <unordered_map>
#include <pthread.h>

#define SERVER_PORT 12345

#define BUF_SIZE 4096
#define QUEUE_SIZE 10

struct SA_LA
{
    int sa;
    std::unordered_map<int, std::string> * last_accesses;
};

std::string get_timestamp()
{
    struct tm *data_hora_atual;
    time_t segundos;
    time(&segundos);
    data_hora_atual = localtime(&segundos);
    std::string timestamp = std::to_string(data_hora_atual->tm_mday) + "/" + std::to_string(data_hora_atual->tm_mon + 1) + "/" + std::to_string(data_hora_atual->tm_year + 1900) + "-" + std::to_string(data_hora_atual->tm_hour) + ":" + std::to_string(data_hora_atual->tm_min) + ":" + std::to_string(data_hora_atual->tm_sec);
    return timestamp;
}

void fatal (char *string){
    printf("%s\n", string);
    exit(1);
}

void * routine(void * args)
{
    sleep(5);
    int sa, fd, bytes;
    char buf[BUF_SIZE], msg[BUF_SIZE];
    
    SA_LA *sa_la = (SA_LA*)args;

    sa = sa_la->sa;

    read(sa, msg, BUF_SIZE);

    char* client_id_str = strtok(msg, "-");
    strcpy(buf, strtok(NULL, "-"));

    char* endptr;
    int client_id = (int) strtol(client_id_str, &endptr, 10);
    sleep(5);
    
    if (strcasecmp(buf, "MyLastAccess") == 0)
    {
        if (sa_la->last_accesses->count(client_id) > 0)
            write(sa, sa_la->last_accesses->at(client_id).c_str(), sa_la->last_accesses->at(client_id).size()+1);
        else
            write(sa, "NULL\n", 6);
    }
    else
    {
        std::string timestamp = get_timestamp();
        if (sa_la->last_accesses->count(client_id) == 0)
            sa_la->last_accesses->insert({client_id, timestamp});
        else
            sa_la->last_accesses->at(client_id) = timestamp;
        fd = open(buf, O_RDONLY);
        if (fd<0){
            write(sa, "File not found\n", 15);
            close(sa);
            free(sa_la);
            pthread_exit(NULL);
        }
        write(sa, "OK\n", 3);
        while (1)
        {
            bytes = read(fd, buf, BUF_SIZE);
            if (bytes<=0) break;
            write(sa, buf, bytes);
        }
        close(fd);
        
    }
    close(sa);
    free(sa_la);
}

int main (int argc, char **argv){
    int s, b, l, fd, sa, bytes, on = 1;
    char buf[BUF_SIZE];
    struct sockaddr_in channel;
    if (argc!=2) fatal("Usage: server port-number");
    
    char* port_str = argv[1];
    char* endptr;
    int port = (int) strtol(port_str, &endptr, 10);
    
    memset(&channel, 0, sizeof(channel));
    
    channel.sin_family = AF_INET; 
    channel.sin_addr.s_addr = htonl(INADDR_ANY);
    channel.sin_port = htons(port);
    

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s<0) fatal("socket failed");
    
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (char *)&on, sizeof(on));
    

    b = bind(s, (struct sockaddr *)&channel, sizeof(channel));
    if (b<0) fatal("bind failed");
    
    l = listen(s, QUEUE_SIZE);
    if (l<0) fatal("listen failed");
    
    std::unordered_map<int, std::string> last_accesses;
    
    while (1)
    {
        sa = accept(s, 0, 0);
        if (sa<0) fatal("accept failed");
        pthread_t thread_id;
        int rstatus;

        SA_LA *sa_la = (SA_LA*)malloc(sizeof(SA_LA));
        sa_la->sa = sa;
        sa_la->last_accesses = &last_accesses;
        
        rstatus = pthread_create (&thread_id, NULL, routine, sa_la);

        if(rstatus != 0) printf("Erro ao criar o thread");
        pthread_detach(thread_id);
    }
    
}