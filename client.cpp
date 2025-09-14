#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string>
#include <strings.h>

#define SERVER_PORT 12345
#define BUF_SIZE 8192

void fatal (char *string){
    printf("%s\n", string);
    exit(1);
}

int main (int argc, char **argv){
    int c, s, bytes;
    char buf[BUF_SIZE];
    struct hostent *h;
    struct sockaddr_in channel;

    if (argc<4 || argc>5) fatal("Usage: client ID server-name MyGet file-name OR client ID server-name MyLastAccess");
    if (argc == 4 && strcasecmp(argv[3], "MyLastAccess") != 0) fatal("Usage: client ID server-name MyLastAccess");
    if (argc == 5 && strcasecmp(argv[3], "MyGet") != 0) fatal("Usage: client ID server-name MyGet file-name");
    
    char* host = strtok(argv[2],":");
    char* port_str = strtok(NULL,":");

    char* endptr;
    int port = (int) strtol(port_str, &endptr, 10);
    h = gethostbyname(host);

    if (!h) fatal("gethostbyname failed");
    
    s = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    
    if (s<0) fatal("socket");
    
    
    memset(&channel, 0, sizeof(channel));
    
    channel.sin_family = AF_INET; 
    
    memcpy(&channel.sin_addr.s_addr, h->h_addr, h->h_length);
    
    channel.sin_port = htons(port);
    

    c = connect(s, (struct sockaddr *)&channel, sizeof(channel));
    if (c<0) fatal("connect failed");


    std::string msg = std::string(argv[1]) + "-";


    if (argc == 5) {
        msg += std::string(argv[4]);
        write(s, msg.c_str(), msg.size() + 1);
    } else {
        msg += std::string(argv[3]);
        write(s, msg.c_str(), msg.size() + 1);
    }
    
    

    bytes = read(s, buf, BUF_SIZE);
    if (bytes <= 0) exit(0);
    char *p_nl = (char *)memchr(buf, '\n', bytes);
    int header_len = 0;

    if (p_nl) {
        header_len = (p_nl - buf) + 1;
    } else {
        header_len = bytes;
    }

    write(1, buf, header_len);
    if (header_len > 0 && buf[header_len - 1] != '\n') write(1, "\n", 1);

    FILE *fp = NULL;
    if (argc == 5) {
        fp = fopen(argv[4], "wb");
        if (!fp) fatal("fopen failed");
    }
    
    if (bytes > header_len) {
        int leftover = bytes - header_len;
        if (fp) {
            fwrite(buf + header_len, 1, leftover, fp);
        } else {
            write(1, buf + header_len, leftover);
        }
    }

    while ((bytes = read(s, buf, BUF_SIZE)) > 0) {
        if (fp) {
            fwrite(buf, 1, bytes, fp);
        } else {
            write(1, buf, bytes);
        }
    }

    if (fp) fclose(fp);
    close(s);
}