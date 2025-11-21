/*
 * main.c
 *
 * TCP Client - Weather Application
 * Reti di Calcolatori (ITPS) - Esonero
 */

#if defined WIN32
#include <winsock.h>
#else
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "protocol.h"

#define NO_ERROR 0

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

// --------------------------------------------------
// Funzione di stampa uso corretto
// --------------------------------------------------
void print_usage() {
    printf("Uso corretto:\n");
    printf("./client-project [-s server] [-p port] -r \"type city\"\n");
}

int main(int argc, char *argv[]) {

#if defined WIN32
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
    if (result != NO_ERROR) {
        printf("Error at WSAStartup()\n");
        return 0;
    }
#endif

    // --------------------------------------------------
    // Default parameters
    // --------------------------------------------------
    char server_ip[64] = "127.0.0.1";
    int port = SERVER_PORT;
    char request_str[128] = "";
    int has_request = 0;

    // --------------------------------------------------
    // Parse command-line arguments
    // --------------------------------------------------
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            strncpy(server_ip, argv[i + 1], sizeof(server_ip));
        }
        else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            port = atoi(argv[i + 1]);
        }
        else if (strcmp(argv[i], "-r") == 0 && i + 1 < argc) {
            strncpy(request_str, argv[i + 1], sizeof(request_str));
            has_request = 1;
        }
    }

    if (!has_request) {
        print_usage();
        clearwinsock();
        return 1;
    }

    // --------------------------------------------------
    // Parse "type city"
    // --------------------------------------------------
    weather_request_t request;
    memset(&request, 0, sizeof(request));

    request.type = request_str[0];

    // copia tutto il resto come city
    if (strlen(request_str) > 2) {
        strncpy(request.city, request_str + 2, MAX_CITY_LEN);
    } else {
        strcpy(request.city, "");
    }

    // --------------------------------------------------
    // Create socket
    // --------------------------------------------------
    int my_socket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (my_socket < 0) {
        perror("socket() failed");
        clearwinsock();
        return -1;
    }

    // --------------------------------------------------
    // Configure server address
    // --------------------------------------------------
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);

    // --------------------------------------------------
    // Connect to server
    // --------------------------------------------------
    if (connect(my_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Errore di connessione al server.\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    // --------------------------------------------------
    // Send request
    // --------------------------------------------------
    send(my_socket, (char *)&request, sizeof(request), 0);

    // --------------------------------------------------
    // Receive response
    // --------------------------------------------------
    weather_response_t response;
    int bytes_received = recv(my_socket, (char *)&response, sizeof(response), 0);

    if (bytes_received <= 0) {
        printf("Errore nella ricezione della risposta dal server.\n");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    // --------------------------------------------------
    // Output (EXACT FORMAT REQUIRED BY THE ASSIGNMENT)
    // --------------------------------------------------
    printf("Ricevuto risultato dal server ip %s. ", server_ip);

    // Success
    if (response.status == STATUS_OK) {

        // Format based on type
        if (response.type == 't') {
            printf("%s: Temperatura = %.1f°C\n", request.city, response.value);
        }
        else if (response.type == 'h') {
            printf("%s: Umidità = %.1f%%\n", request.city, response.value);
        }
        else if (response.type == 'w') {
            printf("%s: Vento = %.1f km/h\n", request.city, response.value);
        }
        else if (response.type == 'p') {
            printf("%s: Pressione = %.1f hPa\n", request.city, response.value);
        }
    }
    else {
        // Error cases
        if (response.status == STATUS_CITY_NOT_AVAILABLE) {
            printf("Città non disponibile\n");
        }
        else if (response.status == STATUS_INVALID) {
            printf("Richiesta non valida\n");
        }
    }

    // --------------------------------------------------
    // Close socket
    // --------------------------------------------------
    closesocket(my_socket);
    clearwinsock();

    return 0;
}
