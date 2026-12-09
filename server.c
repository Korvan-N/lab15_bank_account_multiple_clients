/**********************************************
*  Filename: server.c
*  Description: bank server that utilizes tcp to communicate with clients. Max 2 Connections.
*  Project name: Producer/consumer problem for bank account
*  Author: korvan nameni
*  Date: 12/8/2026
*  Class: CPE 2600-111
*  Note: gcc -o server server.c
***********************************************/  
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>

// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "172.28.103.78" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234
#define NUMCLIENTS 2
#define NUMACCOUNTS 3

struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, len, n;
pthread_mutex_t mutex;
typedef struct Args{
  int csock;
} Args;

int server_init();
void transact(int action, float transaction, float* currentamount, char* outbuf, int accountnum);
void* handle_thread(void *args);
int updatebank(int* accounts, float* balances);

int main (void)
{

  pthread_mutex_init(&mutex, NULL); //initialize mutex
  char line[MAX];
  server_init();
  pthread_t pthreads[NUMCLIENTS];
  int i = 0;
  while (i < NUMCLIENTS) //Try to accept a client request
  {
    printf("server: accepting %d more new connection(s) ...\n", NUMCLIENTS-i);
    len = sizeof(client_addr);
    csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
    if (csock < 0)
    {
      printf("server accept error \n");
    }
    printf("server accepted a client connection from \n");
    printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    Args *args = malloc(sizeof(Args));
    args->csock = csock;
    pthread_create(&pthreads[i], NULL, handle_thread, args);
    i++;
  }
  while(i > 0){
    i--;
    pthread_join(pthreads[i], NULL);
  }
}

int server_init()
{
  printf("create stream socket\n");
  mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (mysock < 0)
  {
    printf("socket call failed\n");
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("bind the socket");
  r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("bind failed\n");
  }
  printf("server is listening  ...\n");
  listen(mysock, 5); // queue length of 5
  printf("server init done\n");
}

void transact(int action, float transaction, float* currentamount, char* outbuf, int accountnum){ //inputs already checked by caller
  time_t timevar;
  struct tm* info;
  char timebuf[BUFLEN];
  char* op = action == 0 ? "Deposit" : "Withdraw"; //print deposit or withdraw based on input
  FILE* fp;

  *currentamount = action == 0 ? *currentamount + transaction : *currentamount - transaction; //if action == 0 deposit, so add else subtract

  sprintf(outbuf, "%s of $%.02f successful. New balance: $%.02f\nEnter command(withdraw <amount>, deposit <amount>, balance, exit): ", op, transaction, *currentamount);

  /*get time and print*/
  time(&timevar);
  info = localtime(&timevar); //update time
  strftime(timebuf, BUFLEN, "%a %b %d %H:%M:%S %Y", info); // day month year hour:minute:second year
  printf("%s\n - Account: %d - %s of $%.02f successful. New balance: $%.02f\n", timebuf, accountnum, op, transaction, *currentamount);
  /*append to log*/
  pthread_mutex_lock(&mutex);
  fp = fopen("logfile.csv", "a");
  fprintf(fp, "%s\n - Account: %d - %s of $%.02f successful. New balance: $%.02f\n", timebuf, accountnum, op, transaction, *currentamount);
  fclose(fp);
  pthread_mutex_unlock(&mutex);
  /*update bank*/
  int tmpbanknums[NUMACCOUNTS];
  float tmpbalances[NUMACCOUNTS];
  updatebank(tmpbanknums, tmpbalances);
  pthread_mutex_lock(&mutex);
  fp = fopen("bank.csv", "w"); //re-write bank
  for(int i = 0; i < NUMACCOUNTS; i++){
    if(tmpbanknums[i] == accountnum) tmpbalances[i] = *currentamount; //replace current budget with new budget
    fprintf(fp, "%d %.02f\n", tmpbanknums[i], tmpbalances[i]); //write to bank
  }
  fclose(fp);
  pthread_mutex_unlock(&mutex);
}


void* handle_thread(void *args){
  Args* arguments = args;
  int csock = arguments->csock;
  //init variables
  int accounts[NUMACCOUNTS];
  float balances[NUMACCOUNTS];
  float* amnt; //budget for an account
  int accountnum = 0;
  char* arg1;
  char* arg2;
  char outbuf[BUFLEN];
  char line[BUFLEN];

  /*parse bank variables*/
  updatebank(accounts, balances);

  strcpy(outbuf,"available accounts: 123, 456\nenter account number: ");
  int stage = 0;
  while(1)
  {
    write(csock, outbuf, strlen(outbuf));
    n = read(csock, line, MAX); //get client input
    line[n-1] = '\0';
    if (n == 0){
      if(accountnum){
        printf("client accessing account %d exited\n", accountnum);
      }
      else{
        printf("client accessing no account exited.\n");
      }
      return 0;
    }
    if(stage == 0){ // stage 0: choose an account
      
      
      for(int i = 0; i < sizeof(accounts)/sizeof(accounts[0]); i++){ //loop thru each available account
        if(accounts[i] == atoi(line)){
          accountnum = accounts[i]; //if the account number exists, save it to accountnum
          amnt = &balances[i]; //get balance
          stage = 1; //move to next stage
          sprintf(outbuf, "Your balance: $%.02f\nEnter command(withdraw <amount>, deposit <amount>, balance, exit): ", *amnt); //initial message for stage 1
          break;
        }
      }
      if(stage == 0){ // account number not found
        strcpy(outbuf,"this account does not exist. please use an existing account.\nenter account number: ");
      }
    }


    if(stage == 1){ //stage 1: withdraw deposit stage
      char optionbuf[BUFLEN];
      double transaction;
      arg1 = strtok(line, " "); //arg 1
      arg2 = strtok(NULL, " "); //get pending transaction amount (arg 2)
      if(arg2 != NULL){ //2 arguments
        strcpy(optionbuf,arg1); //get deposit/withdraw option
        if(strcmp(optionbuf, "withdraw") == 0 && (transaction = atof(arg2)) >= 0 && transaction <= *amnt){ //verify withdraw input
          updatebank(accounts, balances);
          transact(1, transaction, amnt, outbuf, accountnum); //complete withdraw
        }
        else if(strcmp(optionbuf, "deposit") == 0 && (transaction = atof(arg2)) >= 0){ //verify deposit input
          updatebank(accounts, balances);
          transact(0, transaction, amnt, outbuf, accountnum); //complete deposit
        }
        else{ //bad inputs then reprompt
          strcpy(outbuf, "Enter command(withdraw <amount>, deposit <amount>, balance, exit):"); 
        }
      }
      else if(arg1 != NULL){ //1 argument
        strcpy(optionbuf, arg1);
        if(strcmp(optionbuf, "balance") == 0){
          updatebank(accounts, balances);
          sprintf(outbuf, "Balance: $%.02f\nEnter command(withdraw <amount>, deposit <amount>, balance, exit):", *amnt);
        }
      }
      else{ //if no/bad input then re-prompt
        strcpy(outbuf, "Enter command(withdraw <amount>, deposit <amount>, balance, exit):");
      }
    }
  }
}

/**
 * update bank
 * inputs: account array, balance array
 * return number of accounts
 */
int updatebank(int* accounts, float* balances){
  /*parse bank variables*/
  char line[BUFLEN];
  pthread_mutex_lock(&mutex);
  FILE* bankfp = fopen("bank.csv", "r");
  if(bankfp == NULL){
    perror("open bank");
    exit(0);
  }
  int i = 0;
  while(fgets(line, sizeof(line), bankfp)!=NULL){
    accounts[i] = atoi(strtok(line, " "));
    balances[i] = atof(strtok(NULL, " "));
    i++;
  }
  fclose(bankfp);
  pthread_mutex_unlock(&mutex);
  return i;
}