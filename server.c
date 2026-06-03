#include "constants.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>         
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <dirent.h>
#include <stdbool.h>

struct queue_message {
    long type;
    int fd;
};

// Globals.
char menu[MESSAGE_SIZE];
int menu_len;
int message_queue_id = -1;

// Threads.
void main_thread(void *);
void reader_thread();
void writer_thread();
void delete_thread();

// Server.
bool read_from_client(int, char*);
bool read_char_from_client(int, char*);

void send_message_to_client(int, char*);

void read_message_from_queue(struct queue_message *, long);
void write_message_to_queue(struct queue_message *);

// Utils.
char* load_asset();
void log_message(const char *, ...);

int main(int argc, char * argv[]) {
    struct sockaddr_in socket_server, socket_client;
    int socket_id;
    int longsock_in = sizeof(struct sockaddr_in);
    
    // Trata de crear el socket.
    socket_id = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_id == -1) {
        printf("Error al crear el socket \n");
        exit(0);
    }
    printf("Socket creado correctamente. ID: %d \n", socket_id);
    
    // Llenar la estructura del socket.
    socket_server.sin_family = AF_INET; // IPv4.
    socket_server.sin_addr.s_addr = inet_addr(argv[1]); // Dirección IP.
    socket_server.sin_port = htons(atoi(argv[2])); // Puerto.
    memset(socket_server.sin_zero, 0, 8); // Rellenar con ceros el resto de la estructura.
    
    // Asociar el socket a la dirección y puerto especificados.
    int fd = bind(socket_id, (struct sockaddr *)&socket_server, longsock_in);
    
    // Escuchar conexiones entrantes.
    listen(socket_id, MAX_CLIENTS);
    printf("Servidor escuchando en %s \n", argv[2]);

    // Menu cache.
    load_asset(menu, "menu");
    menu_len = strlen(menu);

    // Setup message queue.
    message_queue_id = msgget(MESSAGE_QUEUE_KEY, 0600 | IPC_CREAT);
    if (message_queue_id == -1) {
        printf("Error al crear la cola de mensajes \n");
        exit(0);
    }

    // Launch threads.
    pthread_t reader; //, writer, deleter;
    pthread_create(&reader, NULL, (void *)reader_thread, NULL);

    printf("\n--- Esperando conexiones de clientes --- \n\n");
    while(1) {
        // Esperar a que un cliente se conecte.
        int fd = accept(socket_id, (struct sockaddr *) &socket_client, &longsock_in); 
        if (fd != -1) {
            log_message("Cliente conectado. ID: %d", fd);

            pthread_t main_clinet_thread;
            pthread_create(
                &main_clinet_thread,    // Thread ID.
                NULL,                   // Thread attributes.
                (void *)main_thread,    // Function to execute.
                (void *)&fd             // Argument to pass to the function (Field descriptor).
            );        
        }
    }

    // Close the socket.
    close(fd);
    exit(0);
}

/* --------- THREADS ---------- */
void main_thread(void *arg) {
    int fd = *((int *)arg);
    char input[MESSAGE_SIZE] = { '\0' };
    struct queue_message message_buffer = {
        .fd = fd
    };


    // Send the menu to the client.
    send_message_to_client(fd, menu);

    while (input[0] != 'q') {
        // Read input from the client.
        bool res = read_char_from_client(fd, input); 
        if (!res) {
            break;
        }

        switch (input[0]) {
            case '1':   // Option 1: Read directories. 
                message_buffer.type = READER_MESSAGE_TYPE;
                write_message_to_queue(&message_buffer);
                break;
            case '2':
                send_message_to_client(fd, "Opción 2 seleccionada.");
                break;
            case 'q':
                send_message_to_client(fd, "Saliendo...");
                break;
            default:
                send_message_to_client(fd, "Opción no válida.");
        }
    }

    fflush(stdout);
    log_message("Client disconnected. ID: %d", fd);

    pthread_exit(NULL);
}

void reader_thread() {
    struct queue_message message_buffer;
    char buffer[MESSAGE_SIZE];

    log_message("Reader thread started.");

    while(1) {
        // Read messages from the message queue and log them.
        read_message_from_queue(&message_buffer, READER_MESSAGE_TYPE);

        // Log the message.
        log_message("Reader thread: Client %d is reading a directory.", message_buffer.fd);

        // Clean buffer.
        memset(buffer, 0, MESSAGE_SIZE);
        
        // Read the directory and write the result to the buffer.
        DIR *dir = opendir("./files");

        if (dir != NULL) {
            struct dirent *entry;

            while ((entry = readdir(dir)) != NULL) {
                if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                    continue;
                }

                if (strlen(buffer) + strlen(entry->d_name) + 2 >= MESSAGE_SIZE) {
                    break;
                }

                strcat(buffer, entry->d_name);
                strcat(buffer, "\n");
            }

            closedir(dir);
        }

        // Send the result back to the client.
        send_message_to_client(message_buffer.fd, buffer);
    }
}

/* --------- SERVER ---------- */
bool read_from_client(int fd, char *input) {
    int bytes_read = read(fd, input, MESSAGE_SIZE);
    return bytes_read > 0;
}

bool read_char_from_client(int fd, char *input) {
    bool res = read_from_client(fd, input);

    // Do not care about the rest of the buffer, just the first character.
    input[1] = '\0'; 

    return res;
}

void send_message_to_client(int fd, char *message) {
    char buffer[MESSAGE_SIZE];

    // Clear the buffer and copy the message to it, then send it to the client.
    memset(buffer, 0, MESSAGE_SIZE);

    // Copy the message to the buffer and send it to the client.
    strncpy(buffer, message, MESSAGE_SIZE);

    // Send the message to the client.
    write(fd, buffer, MESSAGE_SIZE);
}

void read_message_from_queue(struct queue_message *message_buffer, long type) {
    msgrcv(message_queue_id, message_buffer, sizeof(int), type, 0);
}

void write_message_to_queue(struct queue_message *message_buffer) {
    msgsnd(message_queue_id, message_buffer, sizeof(int), 0);
}

/* --------- UTILS ---------- */
char* load_asset(char* asset, const char* filename) {
    char filepath[MESSAGE_SIZE];
    snprintf(filepath, MESSAGE_SIZE, "assets/%s", filename);

    int file = open(filepath, O_RDONLY);
    if (file != -1) {
        read(file, asset, MESSAGE_SIZE);
        close(file);
    }

    return asset;
} 

void log_message(const char *format, ...) {
    for (int i = 0; i < 50; i++) {
        printf("-");
    }
    printf("\n\n");

    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    printf("\n\n");

    for (int i = 0; i < 50; i++) {
        printf("-");
    }
    printf("\n");
}