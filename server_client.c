#include "server.h"

#define DEFAULT_ROOM "Lobby"

// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern struct room *rooms_head;

extern const char *server_MOTD;

/* Reader-writer helper functions */
static void reader_enter(void) {
    pthread_mutex_lock(&mutex);
    numReaders++;
    if (numReaders == 1) {
        pthread_mutex_lock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

static void reader_exit(void) {
    pthread_mutex_lock(&mutex);
    numReaders--;
    if (numReaders == 0) {
        pthread_mutex_unlock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

static void writer_enter(void) {
    pthread_mutex_lock(&rw_lock);
}

static void writer_exit(void) {
    pthread_mutex_unlock(&rw_lock);
}

/*
 * Trim whitespace helper
 */
char *trimwhitespace(char *str)
{
  char *end;

  while(isspace((unsigned char)*str)) str++;

  if(*str == 0)
    return str;

  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  end[1] = '\0';

  return str;
}

/*
 * Main thread for each client.
 */
void *client_receive(void *ptr) {
   int client = *(int *) ptr;  // socket
  
   int received, i;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];  // data buffer  
   char tmpbuf[MAXBUFF];    
   char cmd[MAXBUFF], username[30];
   char *arguments[80];

   struct node *currentUser;
    
   send(client  , server_MOTD , strlen(server_MOTD) , 0 ); // MOTD

   // Creating the guest user name
   sprintf(username,"guest%d", client);

   writer_enter();
   head = insertFirstU(head, client , username);
   ensureRoomExists(DEFAULT_ROOM);
   currentUser = findBySocket(head, client);
   if (currentUser) {
       addRoomToUser(currentUser, DEFAULT_ROOM);
   }
   writer_exit();
   
   while (1) {
       
      if ((received = read(client , buffer, MAXBUFF)) > 0) {
      
            buffer[received] = '\0'; 
            strcpy(cmd, buffer);  
            strcpy(sbuffer, buffer);
         
            /////////////////////////////////////////////////////
            // tokenize
            arguments[0] = strtok(cmd, delimiters);

            i = 0;
            while( arguments[i] != NULL && i < 79 ) {
                arguments[++i] = strtok(NULL, delimiters); 
                if (arguments[i-1])
                    strcpy(arguments[i-1], trimwhitespace(arguments[i-1]));
            } 
            arguments[i] = NULL;

            if (arguments[0] == NULL) {
                sprintf(buffer, "\nchat>");
                send(client , buffer , strlen(buffer) , 0 );
                continue;
            }

            /////////////////////////////////////////////////////
            // Execute commands
            if(strcmp(arguments[0], "create") == 0 && arguments[1] != NULL)
            {
               printf("create room: %s\n", arguments[1]); 

               writer_enter();
               ensureRoomExists(arguments[1]);
               writer_exit();
              
               sprintf(buffer, "Room %s created.\nchat>", arguments[1]);
               send(client , buffer , strlen(buffer) , 0 ); 
            }
            else if (strcmp(arguments[0], "join") == 0 && arguments[1] != NULL)
            {
               printf("join room: %s\n", arguments[1]);  

               writer_enter();
               currentUser = findBySocket(head, client);
               if (currentUser) {
                   ensureRoomExists(arguments[1]);
                   addRoomToUser(currentUser, arguments[1]);
               }
               writer_exit();
              
               sprintf(buffer, "Joined room %s.\nchat>", arguments[1]);
               send(client , buffer , strlen(buffer) , 0 ); 
            }
            else if (strcmp(arguments[0], "leave") == 0 && arguments[1] != NULL)
            {
               printf("leave room: %s\n", arguments[1]); 

               writer_enter();
               currentUser = findBySocket(head, client);
               if (currentUser) {
                   removeRoomFromUser(currentUser, arguments[1]);
               }
               writer_exit();

               sprintf(buffer, "Left room %s.\nchat>", arguments[1]);
               send(client , buffer , strlen(buffer) , 0 ); 
            } 
            else if (strcmp(arguments[0], "connect") == 0 && arguments[1] != NULL)
            {
               printf("connect to user: %s \n", arguments[1]);

               writer_enter();
               currentUser = findBySocket(head, client);
               struct node *target = findU(head, arguments[1]);
               if (currentUser && target) {
                   addDMConnection(currentUser, target->username);
                   addDMConnection(target, currentUser->username);
                   sprintf(buffer, "DM connection established with %s.\nchat>", arguments[1]);
               } else {
                   sprintf(buffer, "User %s not found.\nchat>", arguments[1]);
               }
               writer_exit();

               send(client , buffer , strlen(buffer) , 0 ); 
            }
            else if (strcmp(arguments[0], "disconnect") == 0 && arguments[1] != NULL)
            {             
               printf("disconnect from user: %s\n", arguments[1]);
               
               writer_enter();
               currentUser = findBySocket(head, client);
               struct node *target = findU(head, arguments[1]);
               if (currentUser && target) {
                   removeDMConnection(currentUser, target->username);
                   removeDMConnection(target, currentUser->username);
                   sprintf(buffer, "DM connection removed with %s.\nchat>", arguments[1]);
               } else {
                   sprintf(buffer, "User %s not found.\nchat>", arguments[1]);
               }
               writer_exit();
                
               send(client , buffer , strlen(buffer) , 0 ); 
            }                  
            else if (strcmp(arguments[0], "rooms") == 0)
            {
                printf("List all the rooms\n");
              
                reader_enter();
                listAllRooms(rooms_head, buffer, sizeof(buffer));
                reader_exit();
       
                strcat(buffer, "chat>");
                send(client , buffer , strlen(buffer) , 0 );                            
            }   
            else if (strcmp(arguments[0], "users") == 0)
            {
                printf("List all the users\n");
              
                reader_enter();
                listAllUsers(head, buffer, sizeof(buffer));
                reader_exit();
                
                strcat(buffer, "chat>");
                send(client , buffer , strlen(buffer) , 0 ); 
            }                           
            else if (strcmp(arguments[0], "login") == 0 && arguments[1] != NULL)
            {
                char newname[30];
                strncpy(newname, arguments[1], sizeof(newname)-1);
                newname[sizeof(newname)-1] = '\0';

                writer_enter();
                currentUser = findBySocket(head, client);
                if (currentUser == NULL) {
                    sprintf(buffer, "Error: user not found.\nchat>");
                } else if (findU(head, newname) != NULL) {
                    sprintf(buffer, "Error: username already taken.\nchat>");
                } else {
                    char oldname[30];
                    strncpy(oldname, currentUser->username, sizeof(oldname)-1);
                    oldname[sizeof(oldname)-1] = '\0';

                    strncpy(currentUser->username, newname, sizeof(currentUser->username)-1);
                    currentUser->username[sizeof(currentUser->username)-1] = '\0';

                    updateDMUsername(oldname, newname);
                    sprintf(buffer, "Logged in as %s.\nchat>", newname);
                }
                writer_exit();

                send(client , buffer , strlen(buffer) , 0 ); 
            } 
            else if (strcmp(arguments[0], "help") == 0 )
            {
                sprintf(buffer,
                        "login <username> - \"login with username\" \n"
                        "create <room> - \"create a room\" \n"
                        "join <room> - \"join a room\" \n"
                        "leave <room> - \"leave a room\" \n"
                        "users - \"list all users\" \n"
                        "rooms -  \"list all rooms\" \n"
                        "connect <user> - \"connect to user\" \n"
                        "disconnect <user> - \"disconnect to user\" \n"
                        "exit/logout - \"exit chat\" \n"
                        "help - \"show this help\" \n"
                        "chat>");
                send(client , buffer , strlen(buffer) , 0 ); 
            }
            else if (strcmp(arguments[0], "exit") == 0 || strcmp(arguments[0], "logout") == 0)
            {
                writer_enter();
                head = deleteUserBySocket(head, client);
                writer_exit();

                close(client);
                break;    // end thread
            }                         
            else { 
                 /////////////////////////////////////////////////////////////
                 // sending a chat message

                 reader_enter();
                 currentUser = findBySocket(head, client);
                 const char *fromName = currentUser ? currentUser->username : "unknown";

                 sprintf(tmpbuf,"\n::%s> %s\nchat>", fromName, sbuffer);
                 strcpy(sbuffer, tmpbuf);
                       
                 struct node *u = head;
                 while(u != NULL) {

                     if(client != u->socket){  // dont send to yourself 
                         int sendFlag = 0;

                         if (currentUser && usersShareRoom(currentUser, u)) {
                             sendFlag = 1;
                         } else if (currentUser && isDirectlyConnected(currentUser, u->username)) {
                             sendFlag = 1;
                         }

                         if (sendFlag) {
                             send(u->socket , sbuffer , strlen(sbuffer) , 0 ); 
                         }
                     }
                     u = u->next;
                 }
                 reader_exit();
            }
 
         memset(buffer, 0, sizeof(buffer));
      }
      else if (received == 0) {
          /* client closed connection */
          writer_enter();
          head = deleteUserBySocket(head, client);
          writer_exit();
          close(client);
          break;
      }
   }
   return NULL;
}
