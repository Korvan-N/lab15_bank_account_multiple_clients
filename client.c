/**********************************************
*  Filename: client.c
*  Description: bank kiosk - max 2 connections.
*  Project name: Producer/consumer problem for bank account
*  Author: korvan nameni
*  Date: 12/8/2026
*  Class: CPE 2600-111
*  Note: gcc -o client client.c
***********************************************/  
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
// define some constants 
#define MAX 255
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr;
int sock, r;

int client_init();

int main (void)
{
  int n;
  char line[MAX], ans[MAX];
  client_init();
  while (strcmp(line,"exit")) // processing loop
  {
    n = read(sock, ans, MAX);
    ans[n] = '\0';
    printf("%s", ans);
    bzero(line, MAX);
    fgets(line, MAX, stdin);
    line[strlen(line)-1] = 0; //remove the \n
    n = write(sock, line, MAX);
  }
  printf("exiting...\n");
  return 0;
}

int client_init()
{
  printf("create stream socket\n");
  sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock < 0)
  {
    printf("socket call failed\n");
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("connect to server");
  r = connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("connect failed\n");
  }
  printf("connected ok  ...\n");
  
  printf("client init done\n");
}