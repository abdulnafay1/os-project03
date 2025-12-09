#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

/* Per-user list of rooms */
struct room_node {
    char name[30];
    struct room_node *next;
};

/* Per-user DM connection list */
struct dm_conn {
    char username[30];
    struct dm_conn *next;
};

/* Global list of rooms */
struct room {
    char name[30];
    struct room *next;
};

/* User node */
struct node {
   char username[30];
   int socket;
   struct room_node *rooms;   /* rooms this user belongs to */
   struct dm_conn  *dms;      /* usernames directly connected to */
   struct node *next;
};

/************ USER LIST ************/

/* insert node at the first location */
struct node* insertFirstU(struct node *head, int socket, char *username);

/* find a node with given username */
struct node* findU(struct node *head, char* username);

/* find a node with given socket */
struct node* findBySocket(struct node *head, int socket);

/* delete user with given socket, return new head */
struct node* deleteUserBySocket(struct node *head, int socket);

/* free a single user node (including sublists) */
void freeUser(struct node *u);

/* free all users */
void freeAllUsers(struct node *head);

/************ ROOMS (GLOBAL + PER USER) ************/

/* find room in global list */
struct room* findRoom(struct room *rooms_head, const char *name);

/* ensure a room exists in global list (create if not) */
void ensureRoomExists(const char *name);

/* add room membership to a user */
void addRoomToUser(struct node *user, const char *roomName);

/* remove room membership from a user */
void removeRoomFromUser(struct node *user, const char *roomName);

/* check if user is in room */
int userInRoom(struct node *user, const char *roomName);

/* check if two users share at least one room */
int usersShareRoom(struct node *u1, struct node *u2);

/* list all users into buffer */
void listAllUsers(struct node *head, char *buffer, size_t bufsize);

/* list all rooms into buffer */
void listAllRooms(struct room *rooms_head, char *buffer, size_t bufsize);

/* free all rooms (global list) */
void freeAllRooms(struct room *rooms_head);

/************ DM CONNECTIONS ************/

/* add a DM connection (if not already present) */
void addDMConnection(struct node *user, const char *otherUsername);

/* remove a DM connection */
void removeDMConnection(struct node *user, const char *otherUsername);

/* check if user has DM connection with username */
int isDirectlyConnected(struct node *user, const char *otherUsername);

/* update all DM lists when a user changes username */
void updateDMUsername(const char *oldName, const char *newName);

#endif
