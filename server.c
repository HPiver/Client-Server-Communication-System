#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

#define SERVER_FIFO "/tmp/server_fifo"
#define MAX_CLIENTS 10
#define MAX_BUFFER 256

typedef struct {
    pid_t pid;
    int fd;
    char fifo_name[64];
    int stored_value; // New field to store the value for each client
    int has_stored_value; // Flag to check if the client has stored a value
} ClientInfo;

ClientInfo clients[MAX_CLIENTS];
int client_count = 0;

void handle_client_request(char *buffer) {
    int system_call_number;
    pid_t pid;
    int num_params;
    char result[MAX_BUFFER];

    sscanf(buffer, "%d %d %d", &pid, &system_call_number, &num_params);

    switch (system_call_number) {
        case 1: {
            // Connect system call: Add new client
            char client_fifo[64];
            sscanf(buffer, "%d %d %d %s", &pid, &system_call_number, &num_params, client_fifo);
            int client_fd = open(client_fifo, O_WRONLY);
            if (client_fd < 0) {
                perror("Error opening client FIFO");
                return;
            }
            clients[client_count].pid = pid;
            clients[client_count].fd = client_fd;
            strcpy(clients[client_count].fifo_name, client_fifo);
            clients[client_count].stored_value = 0;
            clients[client_count].has_stored_value = 0; // No stored value initially
            client_count++;
            printf("Client connected: %d, FIFO: %s\n", pid, client_fifo);
            break;
        }
        case 2: {
            // Number to text system call
            int number;
            sscanf(buffer, "%d %d %d %d", &pid, &system_call_number, &num_params, &number);
            const char *numbers[] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"};
            if (number >= 0 && number <= 9) {
                snprintf(result, MAX_BUFFER, "Number %d is %s", number, numbers[number]);
            } else {
                snprintf(result, MAX_BUFFER, "Invalid number: %d", number);
            }
            break;
        }
        case 3: {
            // Text to number system call
            char text[32];
            sscanf(buffer, "%d %d %d %s", &pid, &system_call_number, &num_params, text);
            const char *numbers[] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"};
            int number = -1;
            for (int i = 0; i < 10; i++) {
                if (strcmp(text, numbers[i]) == 0) {
                    number = i;
                    break;
                }
            }
            if (number >= 0) {
                snprintf(result, MAX_BUFFER, "Text %s is %d", text, number);
            } else {
                snprintf(result, MAX_BUFFER, "Invalid text: %s", text);
            }
            break;
        }
        case 4: {
            // Store system call
            int value_to_store;
            sscanf(buffer, "%d %d %d %d", &pid, &system_call_number, &num_params, &value_to_store);
            for (int i = 0; i < client_count; i++) {
                if (clients[i].pid == pid) {
                    clients[i].stored_value = value_to_store;
                    clients[i].has_stored_value = 1; // Mark as having a stored value
                    snprintf(result, MAX_BUFFER, "Value %d stored for client %d", value_to_store, pid);
                    break;
                }
            }
            break;
        }
        case 5: {
            // Recall system call
            for (int i = 0; i < client_count; i++) {
                if (clients[i].pid == pid) {
                    if (clients[i].has_stored_value) {
                        snprintf(result, MAX_BUFFER, "Recalled value for client %d: %d", pid, clients[i].stored_value);
                    } else {
                        snprintf(result, MAX_BUFFER, "No value stored for client %d", pid);
                    }
                    break;
                }
            }
            break;
        }
        case 0: {
            // Exit system call
            printf("Client %d exited.\n", pid);
            for (int i = 0; i < client_count; i++) {
                if (clients[i].pid == pid) {
                    close(clients[i].fd);
                    // Remove client from the list
                    for (int j = i; j < client_count - 1; j++) {
                        clients[j] = clients[j + 1];
                    }
                    client_count--;
                    break;
                }
            }
            return;
        }
        case -1: {
            // Terminate system call
            printf("Terminate server.\n");
            for (int i = 0; i < client_count; i++) {
                close(clients[i].fd);
            }
            unlink(SERVER_FIFO);
            exit(0);
        }
        default:
            snprintf(result, MAX_BUFFER, "Unknown system call: %d", system_call_number);
            break;
    }

    // Send the result to the client
    for (int i = 0; i < client_count; i++) {
        if (clients[i].pid == pid) {
            write(clients[i].fd, result, strlen(result) + 1);
        }
    }
}

int main() {
    char buffer[MAX_BUFFER];

    // Create the well-known server FIFO
    mkfifo(SERVER_FIFO, 0666);
    int server_fd = open(SERVER_FIFO, O_RDONLY);
    if (server_fd < 0) {
        perror("Server FIFO open error");
        exit(1);
    }

    printf("Server is running...\n");

    while (1) {
        // Read client request
        int bytes_read = read(server_fd, buffer, MAX_BUFFER);
        if (bytes_read > 0) {
            handle_client_request(buffer);
        }
    }

    close(server_fd);
    unlink(SERVER_FIFO);
    return 0;
}
