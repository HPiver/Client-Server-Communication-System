#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

#define SERVER_FIFO "/tmp/server_fifo"
#define MAX_BUFFER 256

int main() {
    pid_t pid = getpid();
    char client_fifo[64];
    snprintf(client_fifo, sizeof(client_fifo), "/tmp/client_fifo_%d", pid);

    // Create client-specific FIFO
    mkfifo(client_fifo, 0666);

    // Open the well-known server FIFO
    int server_fd = open(SERVER_FIFO, O_WRONLY);
    if (server_fd < 0) {
        perror("Error opening server FIFO");
        exit(1);
    }

    // Send the connect system call (system call 1)
    char connect_message[MAX_BUFFER];
    snprintf(connect_message, MAX_BUFFER, "%d 1 1 %s", pid, client_fifo);
    write(server_fd, connect_message, strlen(connect_message) + 1);

    // Open client FIFO for reading responses from the server
    int client_fd = open(client_fifo, O_RDONLY);
    if (client_fd < 0) {
        perror("Error opening client FIFO");
        exit(1);
    }

    // Menu loop for interacting with the server
    while (1) {
        int sys_call;
        printf("Enter system call number (2: Num to Text, 3: Text to Num, 0: Exit, -1: Terminate): ");
        scanf("%d", &sys_call);

        if (sys_call == 0 || sys_call == -1) {
            // Exit or terminate system call
            char exit_message[MAX_BUFFER];
            snprintf(exit_message, MAX_BUFFER, "%d %d 0", pid, sys_call);
            write(server_fd, exit_message, strlen(exit_message) + 1);
            break;
        } else if (sys_call == 2) {
            // Number to text
            int number;
            printf("Enter number (0-9): ");
            scanf("%d", &number);
            char request[MAX_BUFFER];
            snprintf(request, MAX_BUFFER, "%d 2 1 %d", pid, number);
            write(server_fd, request, strlen(request) + 1);
        } else if (sys_call == 3) {
            // Text to number
            char text[32];
            printf("Enter text (zero-nine): ");
            scanf("%s", text);
            char request[MAX_BUFFER];
            snprintf(request, MAX_BUFFER, "%d 3 1 %s", pid, text);
            write(server_fd, request, strlen(request) + 1);
        }

        // Read the server's response
        char response[MAX_BUFFER];
        read(client_fd, response, MAX_BUFFER);
        printf("Server response: %s\n", response);
    }

    // Cleanup
    close(client_fd);
    unlink(client_fifo);
    close(server_fd);

    return 0;
}
