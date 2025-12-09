#include "list.h"

/* defined in server.c */
extern struct room *rooms_head;

/************ USER LIST ************/

struct node* insertFirstU(struct node *head, int socket, char *username) {
   if(findU(head,username) == NULL) {

       struct node *link = (struct node*) malloc(sizeof(struct node));
       if (!link) {
           perror("malloc");
           return head;
       }

       link->socket = socket;
       strncpy(link->username, username, sizeof(link->username)-1);
       link->username[sizeof(link->username)-1] = '\0';
       link->rooms = NULL;
       link->dms   = NULL;

       /* insert at front */
       link->next = head;
       head = link;
   }
   else {
       printf("Duplicate: %s\n", username);
   }
   return head;
}

/* find a link with given user */
struct node* findU(struct node *head, char* username) {

   struct node* current = head;

   while(current != NULL) {
       if(strcmp(current->username, username) == 0) {
           return current;
       }
       current = current->next;
   }
   return NULL;
}

/* find by socket */
struct node* findBySocket(struct node *head, int socket) {
    struct node *current = head;
    while (current != NULL) {
        if (current->socket == socket) return current;
        current = current->next;
    }
    return NULL;
}

/* free all room nodes for a user */
static void freeRoomNodes(struct room_node *r) {
    while (r) {
        struct room_node *tmp = r->next;
        free(r);
        r = tmp;
    }
}

/* free all dm nodes for a user */
static void freeDMNodes(struct dm_conn *d) {
    while (d) {
        struct dm_conn *tmp = d->next;
        free(d);
        d = tmp;
    }
}

void freeUser(struct node *u) {
    if (!u) return;
    freeRoomNodes(u->rooms);
    freeDMNodes(u->dms);
    free(u);
}

struct node* deleteUserBySocket(struct node *head, int socket) {
    struct node *prev = NULL;
    struct node *curr = head;

    while (curr) {
        if (curr->socket == socket) {
            if (prev == NULL) {
                head = curr->next;
            } else {
                prev->next = curr->next;
            }
            freeUser(curr);
            return head;
        }
        prev = curr;
        curr = curr->next;
    }
    return head;
}

void freeAllUsers(struct node *head) {
    struct node *curr = head;
    while (curr) {
        struct node *tmp = curr->next;
        freeUser(curr);
        curr = tmp;
    }
}

/************ ROOMS (GLOBAL + PER USER) ************/

struct room* findRoom(struct room *rooms_head_local, const char *name) {
    struct room *curr = rooms_head_local;
    while (curr) {
        if (strcmp(curr->name, name) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

void ensureRoomExists(const char *name) {
    if (!name || !*name) return;
    if (findRoom(rooms_head, name) != NULL) return;

    struct room *r = (struct room*) malloc(sizeof(struct room));
    if (!r) {
        perror("malloc");
        return;
    }
    strncpy(r->name, name, sizeof(r->name)-1);
    r->name[sizeof(r->name)-1] = '\0';
    r->next = rooms_head;
    rooms_head = r;
}

void addRoomToUser(struct node *user, const char *roomName) {
    if (!user || !roomName) return;

    /* check if already present */
    struct room_node *curr = user->rooms;
    while (curr) {
        if (strcmp(curr->name, roomName) == 0) return;
        curr = curr->next;
    }

    struct room_node *rn = (struct room_node*) malloc(sizeof(struct room_node));
    if (!rn) {
        perror("malloc");
        return;
    }
    strncpy(rn->name, roomName, sizeof(rn->name)-1);
    rn->name[sizeof(rn->name)-1] = '\0';
    rn->next = user->rooms;
    user->rooms = rn;
}

void removeRoomFromUser(struct node *user, const char *roomName) {
    if (!user || !roomName) return;

    struct room_node *prev = NULL;
    struct room_node *curr = user->rooms;

    while (curr) {
        if (strcmp(curr->name, roomName) == 0) {
            if (prev == NULL) user->rooms = curr->next;
            else prev->next = curr->next;
            free(curr);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

int userInRoom(struct node *user, const char *roomName) {
    if (!user || !roomName) return 0;
    struct room_node *curr = user->rooms;
    while (curr) {
        if (strcmp(curr->name, roomName) == 0) return 1;
        curr = curr->next;
    }
    return 0;
}

int usersShareRoom(struct node *u1, struct node *u2) {
    if (!u1 || !u2) return 0;
    struct room_node *r1 = u1->rooms;
    while (r1) {
        struct room_node *r2 = u2->rooms;
        while (r2) {
            if (strcmp(r1->name, r2->name) == 0) return 1;
            r2 = r2->next;
        }
        r1 = r1->next;
    }
    return 0;
}

void listAllUsers(struct node *head, char *buffer, size_t bufsize) {
    buffer[0] = '\0';
    size_t used = 0;

    used += snprintf(buffer + used, (used < bufsize) ? bufsize - used : 0,
                     "Users:\n");

    struct node *curr = head;
    while (curr) {
        used += snprintf(buffer + used, (used < bufsize) ? bufsize - used : 0,
                         "- %s\n", curr->username);
        curr = curr->next;
    }
}

void listAllRooms(struct room *rooms_head_local, char *buffer, size_t bufsize) {
    buffer[0] = '\0';
    size_t used = 0;

    used += snprintf(buffer + used, (used < bufsize) ? bufsize - used : 0,
                     "Rooms:\n");

    struct room *curr = rooms_head_local;
    while (curr) {
        used += snprintf(buffer + used, (used < bufsize) ? bufsize - used : 0,
                         "- %s\n", curr->name);
        curr = curr->next;
    }
}

void freeAllRooms(struct room *rooms_head_local) {
    struct room *curr = rooms_head_local;
    while (curr) {
        struct room *tmp = curr->next;
        free(curr);
        curr = tmp;
    }
}

/************ DM CONNECTIONS ************/

void addDMConnection(struct node *user, const char *otherUsername) {
    if (!user || !otherUsername) return;

    struct dm_conn *curr = user->dms;
    while (curr) {
        if (strcmp(curr->username, otherUsername) == 0) return;
        curr = curr->next;
    }

    struct dm_conn *dc = (struct dm_conn*) malloc(sizeof(struct dm_conn));
    if (!dc) {
        perror("malloc");
        return;
    }
    strncpy(dc->username, otherUsername, sizeof(dc->username)-1);
    dc->username[sizeof(dc->username)-1] = '\0';
    dc->next = user->dms;
    user->dms = dc;
}

void removeDMConnection(struct node *user, const char *otherUsername) {
    if (!user || !otherUsername) return;

    struct dm_conn *prev = NULL;
    struct dm_conn *curr = user->dms;

    while (curr) {
        if (strcmp(curr->username, otherUsername) == 0) {
            if (prev == NULL) user->dms = curr->next;
            else prev->next = curr->next;
            free(curr);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

int isDirectlyConnected(struct node *user, const char *otherUsername) {
    if (!user || !otherUsername) return 0;
    struct dm_conn *curr = user->dms;
    while (curr) {
        if (strcmp(curr->username, otherUsername) == 0) return 1;
        curr = curr->next;
    }
    return 0;
}

void updateDMUsername(const char *oldName, const char *newName) {
    if (!oldName || !newName) return;

    /* need access to global user head; declared in server.c */
    extern struct node *head;
    struct node *curr = head;

    while (curr) {
        struct dm_conn *d = curr->dms;
        while (d) {
            if (strcmp(d->username, oldName) == 0) {
                strncpy(d->username, newName, sizeof(d->username)-1);
                d->username[sizeof(d->username)-1] = '\0';
            }
            d = d->next;
        }
        curr = curr->next;
    }
}
