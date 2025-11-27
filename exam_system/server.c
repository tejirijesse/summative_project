/*
 * Exam Server - TCP Server for Online Examination Platform
 * 
 * Features:
 * - Accepts up to 4 concurrent client connections
 * - Authenticates students by username
 * - Sends exam questions from question bank
 * - Receives answers and provides feedback
 * - Maintains active student list
 * 
 * Compilation: gcc -o server server.c -pthread
 * Usage: ./server [port]
 *        Default port: 8888
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <time.h>

#define MAX_CLIENTS 4
#define BUFFER_SIZE 1024
#define MAX_QUESTIONS 50
#define DEFAULT_PORT 8888

/* Question Structure */
typedef struct {
    int id;
    char question[256];
    char answer[100];
} Question;

/* Client Information */
typedef struct {
    int socket;
    char username[50];
    struct sockaddr_in address;
    int active;
    pthread_t thread;
} Client;

/* Valid usernames for authentication */
const char *valid_users[] = {
    "alice", "bob", "charlie", "diana",
    "student1", "student2", "student3", "student4"
};
#define NUM_VALID_USERS 8

/* Global Data */
Question questions[MAX_QUESTIONS];
int question_count = 0;
Client clients[MAX_CLIENTS];
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

/*
 * Load questions from file
 * Format: id|question|answer
 */
int load_questions(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        perror("Error opening questions file");
        return -1;
    }
    
    char line[512];
    question_count = 0;
    
    while (fgets(line, sizeof(line), fp) && question_count < MAX_QUESTIONS) {
        /* Remove newline */
        line[strcspn(line, "\n")] = 0;
        
        /* Parse: id|question|answer */
        char *id_str = strtok(line, "|");
        char *question = strtok(NULL, "|");
        char *answer = strtok(NULL, "|");
        
        if (id_str && question && answer) {
            questions[question_count].id = atoi(id_str);
            strncpy(questions[question_count].question, question, 255);
            strncpy(questions[question_count].answer, answer, 99);
            question_count++;
        }
    }
    
    fclose(fp);
    printf("[SERVER] Loaded %d questions from %s\n", question_count, filename);
    return question_count;
}

/*
 * Authenticate username
 */
int authenticate(const char *username) {
    for (int i = 0; i < NUM_VALID_USERS; i++) {
        if (strcmp(username, valid_users[i]) == 0) {
            return 1;  /* Valid */
        }
    }
    return 0;  /* Invalid */
}

/*
 * Get active student count
 */
int get_active_count() {
    int count = 0;
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active) {
            count++;
        }
    }
    pthread_mutex_unlock(&clients_mutex);
    return count;
}

/*
 * List active students
 */
void list_active_students(char *buffer, size_t size) {
    buffer[0] = '\0';
    pthread_mutex_lock(&clients_mutex);
    
    int first = 1;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active) {
            if (!first) strcat(buffer, ", ");
            strcat(buffer, clients[i].username);
            first = 0;
        }
    }
    
    pthread_mutex_unlock(&clients_mutex);
    
    if (buffer[0] == '\0') {
        strcpy(buffer, "(none)");
    }
}

/*
 * Handle individual client
 */
void *handle_client(void *arg) {
    int client_index = *(int *)arg;
    free(arg);
    
    int sock = clients[client_index].socket;
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE];
    
    /* Step 1: Receive username */
    memset(buffer, 0, BUFFER_SIZE);
    int bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        goto cleanup;
    }
    
    buffer[strcspn(buffer, "\n")] = 0;  /* Remove newline */
    
    /* Step 2: Authenticate */
    if (!authenticate(buffer)) {
        send(sock, "AUTH_FAILED\n", 12, 0);
        printf("[SERVER] Authentication failed for '%s'\n", buffer);
        goto cleanup;
    }
    
    /* Store username and mark active */
    pthread_mutex_lock(&clients_mutex);
    strncpy(clients[client_index].username, buffer, 49);
    clients[client_index].active = 1;
    pthread_mutex_unlock(&clients_mutex);
    
    send(sock, "AUTH_SUCCESS\n", 13, 0);
    printf("[SERVER] '%s' authenticated successfully\n", 
           clients[client_index].username);
    
    /* Send active students list */
    char active_list[512];
    list_active_students(active_list, sizeof(active_list));
    snprintf(response, BUFFER_SIZE, "ACTIVE_STUDENTS:%s\n", active_list);
    send(sock, response, strlen(response), 0);
    
    /* Step 3: Send random question */
    if (question_count == 0) {
        send(sock, "ERROR:No questions available\n", 29, 0);
        goto cleanup;
    }
    
    int q_index = rand() % question_count;
    Question *q = &questions[q_index];
    
    snprintf(response, BUFFER_SIZE, "QUESTION:%s\n", q->question);
    send(sock, response, strlen(response), 0);
    
    printf("[SERVER] Sent question %d to '%s': %s\n",
           q->id, clients[client_index].username, q->question);
    
    /* Step 4: Receive answer */
    memset(buffer, 0, BUFFER_SIZE);
    bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        goto cleanup;
    }
    
    buffer[strcspn(buffer, "\n")] = 0;
    
    /* Step 5: Validate and send feedback */
    int correct = (strcasecmp(buffer, q->answer) == 0);
    
    if (correct) {
        snprintf(response, BUFFER_SIZE, 
                 "CORRECT:Your answer '%s' is correct!\n", buffer);
    } else {
        snprintf(response, BUFFER_SIZE,
                 "INCORRECT:Your answer '%s' is wrong. Correct answer: %s\n",
                 buffer, q->answer);
    }
    
    send(sock, response, strlen(response), 0);
    
    printf("[SERVER] '%s' answered '%s' - %s\n",
           clients[client_index].username,
           buffer,
           correct ? "CORRECT" : "INCORRECT");
    
    /* Send thank you message */
    send(sock, "THANKYOU:Thank you for participating!\n", 38, 0);
    
cleanup:
    /* Mark client as inactive */
    pthread_mutex_lock(&clients_mutex);
    clients[client_index].active = 0;
    pthread_mutex_unlock(&clients_mutex);
    
    printf("[SERVER] Client '%s' disconnected\n", 
           clients[client_index].username);
    
    close(sock);
    return NULL;
}

/*
 * Main server loop
 */
int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    
    if (argc > 1) {
        port = atoi(argv[1]);
    }
    
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║           Online Examination Server System                 ║\n");
    printf("╠════════════════════════════════════════════════════════════╣\n");
    printf("║  Port: %d                                                  ║\n", port);
    printf("║  Max Clients: %d                                            ║\n", MAX_CLIENTS);
    printf("╚════════════════════════════════════════════════════════════╝\n\n");
    
    /* Load questions */
    if (load_questions("questions.txt") < 0) {
        fprintf(stderr, "[SERVER] Failed to load questions. Exiting.\n");
        return 1;
    }
    
    /* Initialize clients array */
    memset(clients, 0, sizeof(clients));
    
    /* Seed random number generator */
    srand(time(NULL));
    
    /* Create socket */
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
        return 1;
    }
    
    /* Allow address reuse */
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    /* Bind to port */
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(server_socket, (struct sockaddr *)&server_addr, 
             sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_socket);
        return 1;
    }
    
    /* Listen for connections */
    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("Listen failed");
        close(server_socket);
        return 1;
    }
    
    printf("[SERVER] Listening on port %d...\n\n", port);
    
    /* Accept connections */
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        
        int client_socket = accept(server_socket, 
                                   (struct sockaddr *)&client_addr,
                                   &addr_len);
        
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }
        
        printf("[SERVER] New connection from %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));
        
        /* Find free slot */
        int slot = -1;
        pthread_mutex_lock(&clients_mutex);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (!clients[i].active) {
                slot = i;
                clients[i].socket = client_socket;
                clients[i].address = client_addr;
                break;
            }
        }
        pthread_mutex_unlock(&clients_mutex);
        
        if (slot == -1) {
            /* Server full */
            const char *msg = "SERVER_FULL\n";
            send(client_socket, msg, strlen(msg), 0);
            close(client_socket);
            printf("[SERVER] Connection rejected - server full\n");
            continue;
        }
        
        /* Create thread for client */
        int *slot_ptr = malloc(sizeof(int));
        *slot_ptr = slot;
        
        if (pthread_create(&clients[slot].thread, NULL, 
                          handle_client, slot_ptr) != 0) {
            perror("Thread creation failed");
            free(slot_ptr);
            close(client_socket);
            continue;
        }
        
        pthread_detach(clients[slot].thread);
    }
    
    close(server_socket);
    pthread_mutex_destroy(&clients_mutex);
    
    return 0;
}
