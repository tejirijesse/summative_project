/*
 * Exam Client - TCP Client for Online Examination Platform
 * 
 * Features:
 * - Connects to exam server
 * - Authenticates with username
 * - Receives and displays exam question
 * - Submits answer
 * - Displays feedback from server
 * 
 * Compilation: gcc -o client client.c
 * Usage: ./client [server_ip] [port]
 *        Default: localhost:8888
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024
#define DEFAULT_PORT 8888

/*
 * Parse server response line
 * Format: "TYPE:message"
 */
void parse_response(char *line, char *type, char *message) {
    char *colon = strchr(line, ':');
    if (colon) {
        int type_len = colon - line;
        strncpy(type, line, type_len);
        type[type_len] = '\0';
        strcpy(message, colon + 1);
    } else {
        strcpy(type, line);
        message[0] = '\0';
    }
}

/*
 * Print formatted box message
 */
void print_box(const char *title, const char *message) {
    int len = strlen(message);
    if (len < strlen(title)) len = strlen(title);
    
    printf("\n┌");
    for (int i = 0; i < len + 4; i++) printf("─");
    printf("┐\n");
    
    printf("│  %s", title);
    for (int i = strlen(title); i < len + 2; i++) printf(" ");
    printf("│\n");
    
    if (message[0]) {
        printf("├");
        for (int i = 0; i < len + 4; i++) printf("─");
        printf("┤\n");
        
        printf("│  %s", message);
        for (int i = strlen(message); i < len + 2; i++) printf(" ");
        printf("│\n");
    }
    
    printf("└");
    for (int i = 0; i < len + 4; i++) printf("─");
    printf("┘\n");
}

int main(int argc, char *argv[]) {
    const char *server_ip = "127.0.0.1";  /* localhost */
    int port = DEFAULT_PORT;
    
    if (argc > 1) {
        server_ip = argv[1];
    }
    if (argc > 2) {
        port = atoi(argv[2]);
    }
    
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║         Online Examination System - Student Client        ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    
    /* Create socket */
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }
    
    /* Connect to server */
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid address: %s\n", server_ip);
        close(sock);
        return 1;
    }
    
    printf("\n[CLIENT] Connecting to %s:%d...\n", server_ip, port);
    
    if (connect(sock, (struct sockaddr *)&server_addr, 
                sizeof(server_addr)) < 0) {
        perror("Connection failed");
        close(sock);
        return 1;
    }
    
    printf("[CLIENT] Connected successfully!\n\n");
    
    char buffer[BUFFER_SIZE];
    char type[50];
    char message[BUFFER_SIZE];
    
    /* Step 1: Authentication */
    printf("══════════════════════════════════════════════════════════════\n");
    printf("                       AUTHENTICATION                          \n");
    printf("══════════════════════════════════════════════════════════════\n\n");
    
    printf("Valid usernames: alice, bob, charlie, diana, student1-4\n\n");
    printf("Enter your username: ");
    fflush(stdout);
    
    char username[50];
    if (fgets(username, sizeof(username), stdin) == NULL) {
        fprintf(stderr, "Failed to read username\n");
        close(sock);
        return 1;
    }
    
    /* Send username */
    send(sock, username, strlen(username), 0);
    
    /* Receive auth response */
    memset(buffer, 0, BUFFER_SIZE);
    int bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        fprintf(stderr, "[CLIENT] Server disconnected\n");
        close(sock);
        return 1;
    }
    
    buffer[strcspn(buffer, "\n")] = 0;
    
    if (strcmp(buffer, "AUTH_FAILED") == 0) {
        print_box("AUTHENTICATION FAILED", "Invalid username. Please try again.");
        close(sock);
        return 1;
    } else if (strcmp(buffer, "SERVER_FULL") == 0) {
        print_box("SERVER FULL", "Maximum students reached. Please try later.");
        close(sock);
        return 1;
    }
    
    print_box("✓ AUTHENTICATION SUCCESSFUL", "Welcome to the exam!");
    
    /* Receive active students list */
    memset(buffer, 0, BUFFER_SIZE);
    bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes > 0) {
        buffer[strcspn(buffer, "\n")] = 0;
        parse_response(buffer, type, message);
        if (strcmp(type, "ACTIVE_STUDENTS") == 0) {
            printf("\n📋 Currently active students: %s\n", message);
        }
    }
    
    /* Step 2: Receive Question */
    memset(buffer, 0, BUFFER_SIZE);
    bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        fprintf(stderr, "[CLIENT] Connection lost\n");
        close(sock);
        return 1;
    }
    
    buffer[strcspn(buffer, "\n")] = 0;
    parse_response(buffer, type, message);
    
    if (strcmp(type, "ERROR") == 0) {
        fprintf(stderr, "[CLIENT] Server error: %s\n", message);
        close(sock);
        return 1;
    }
    
    if (strcmp(type, "QUESTION") != 0) {
        fprintf(stderr, "[CLIENT] Unexpected response: %s\n", buffer);
        close(sock);
        return 1;
    }
    
    printf("\n══════════════════════════════════════════════════════════════\n");
    printf("                         EXAM QUESTION                         \n");
    printf("══════════════════════════════════════════════════════════════\n\n");
    printf("❓ %s\n\n", message);
    
    /* Step 3: Submit Answer */
    printf("Your answer: ");
    fflush(stdout);
    
    char answer[256];
    if (fgets(answer, sizeof(answer), stdin) == NULL) {
        fprintf(stderr, "Failed to read answer\n");
        close(sock);
        return 1;
    }
    
    /* Send answer */
    send(sock, answer, strlen(answer), 0);
    
    /* Step 4: Receive Feedback */
    memset(buffer, 0, BUFFER_SIZE);
    bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes <= 0) {
        fprintf(stderr, "[CLIENT] Connection lost\n");
        close(sock);
        return 1;
    }
    
    buffer[strcspn(buffer, "\n")] = 0;
    parse_response(buffer, type, message);
    
    printf("\n══════════════════════════════════════════════════════════════\n");
    printf("                           FEEDBACK                            \n");
    printf("══════════════════════════════════════════════════════════════\n\n");
    
    if (strcmp(type, "CORRECT") == 0) {
        printf("✅ %s\n", message);
    } else if (strcmp(type, "INCORRECT") == 0) {
        printf("❌ %s\n", message);
    } else {
        printf("%s: %s\n", type, message);
    }
    
    /* Step 5: Thank you message */
    memset(buffer, 0, BUFFER_SIZE);
    bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
    if (bytes > 0) {
        buffer[strcspn(buffer, "\n")] = 0;
        parse_response(buffer, type, message);
        if (strcmp(type, "THANKYOU") == 0) {
            printf("\n%s\n", message);
        }
    }
    
    printf("\n══════════════════════════════════════════════════════════════\n");
    printf("                      SESSION COMPLETE                         \n");
    printf("══════════════════════════════════════════════════════════════\n\n");
    
    close(sock);
    return 0;
}
