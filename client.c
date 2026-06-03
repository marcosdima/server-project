#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>         
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include "constants.h"

int socket_id = -1;

void choose_from_menu(void);
void read_from_server(int, char*);
void send_message_to_server(int, char*);
void send_char_to_server(int, char);

int main(int argc, char * argv[]) {
    // Inicializar el socket del cliente.
    struct sockaddr_in socket_server;
    int longsock_in = sizeof(struct sockaddr_in);
    
    // Trata de crear el socket.
    socket_id = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_id == -1) {
        printf("Error al crear el socket \n");
        exit(0);
    }
    
    // Llenar la estructura del socket.
    socket_server.sin_family = AF_INET ;
    socket_server.sin_port = htons(atoi(argv[2]));
    socket_server.sin_addr.s_addr = inet_addr(argv[1]);
    memset(socket_server.sin_zero,0,8);
    
    // Conectar el socket al servidor.
    int con = connect(socket_id, (struct sockaddr *) &socket_server, longsock_in);
    if (con != -1) {
        choose_from_menu();
    }
    exit(0);
}

void choose_from_menu(void) {
    char input = '\0';
    char menu[MESSAGE_SIZE];
    char buffer[MESSAGE_SIZE];

    // Receive the menu from the server.
    read_from_server(socket_id, menu);

    while (input != 'q') {
        // Show menu.
        printf("--------------------\n");
        printf("%s\n", menu);
        
        // Read input from the client.
        scanf(" %c", &input);
        
        // Send the input to the server.
        send_char_to_server(socket_id, input);

        // Read the response from the server.
        read_from_server(socket_id, buffer);
        printf("\nRespuesta del servidor: \n%s\n", buffer);
    }
}

void read_from_server(int fd, char *buffer) {
    int n = read(fd, buffer, MESSAGE_SIZE);
    buffer[n] = '\0';
}

void send_message_to_server(int fd, char *message) {
    char buffer[MESSAGE_SIZE];
    set_buffer(buffer, message);
    write(fd, buffer, MESSAGE_SIZE);
}

void send_char_to_server(int fd, char message) {
    char buffer[MESSAGE_SIZE];
    set_buffer(buffer, &message);
    write(fd, buffer, MESSAGE_SIZE);
}