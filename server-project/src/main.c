/*
 * main.c - TCP Weather Server
 *
 * Implementazione del server per l'esonero di Reti di Calcolatori ITPS.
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

#define DEFAULT_PORT 56700
#define NO_ERROR 0

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

#include <stdlib.h>
#include <time.h>

// inizializza srand una sola volta
static int initialized = 0;

static void init_random() {
    if (!initialized) {
        srand((unsigned int)time(NULL));
        initialized = 1;
    }
}

float get_temperature(void) {
    init_random();
    return ((float)rand() / RAND_MAX) * (40.0f - (-10.0f)) + (-10.0f);
}

float get_humidity(void) {
    init_random();
    return ((float)rand() / RAND_MAX) * (100.0f - 20.0f) + 20.0f;
}

float get_wind(void) {
    init_random();
    return ((float)rand() / RAND_MAX) * (100.0f - 0.0f) + 0.0f;
}

float get_pressure(void) {
    init_random();
    return ((float)rand() / RAND_MAX) * (1050.0f - 950.0f) + 950.0f;
}


// ----------------------------
// Funzione di validazione città
// ----------------------------
int is_supported_city(const char *city) {
    const char *cities[] = {
        "bari","roma","milano","napoli","torino",
        "palermo","genova","bologna","firenze","venezia"
    };

    for (int i = 0; i < 10; i++) {
        if (strcasecmp(city, cities[i]) == 0)
            return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {

#if defined WIN32
    // Initialize Winsock
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
    if (result != NO_ERROR) {
        printf("Error at WSAStartup()\n");
        return 0;
    }
#endif

    int port = DEFAULT_PORT;

    // ----------------------------
    // Parsing argomenti da riga di comando
    // ----------------------------
    if (argc == 3 && strcmp(argv[1], "-p") == 0) {
        port = atoi(argv[2]);
    }

    // ----------------------------
    // Creazione socket
    // ----------------------------
    int my_socket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (my_socket < 0) {
        perror("socket() failed");
        clearwinsock();
        return -1;
    }

    // ----------------------------
    // Configurazione indirizzo server
    // ----------------------------
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // ----------------------------
    // Bind
    // ----------------------------
    if (bind(my_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    // ----------------------------
    // Listen
    // ----------------------------
    if (listen(my_socket, 5) < 0) {
        perror("listen() failed");
        closesocket(my_socket);
        clearwinsock();
        return -1;
    }

    printf("Server in ascolto sulla porta %d...\n", port);

    // ----------------------------
    // Loop infinito
    // ----------------------------
    while (1) {

        struct sockaddr_in client_addr;
        int client_len = sizeof(client_addr);

        int client_socket = accept(my_socket, (struct sockaddr*)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("accept() failed");
            continue;
        }

        char *client_ip = inet_ntoa(client_addr.sin_addr);

        // ----------------------------
        // Ricezione richiesta
        // ----------------------------
        weather_request_t request;

        int bytes_received = recv(client_socket, (char*)&request, sizeof(request), 0);
        if (bytes_received <= 0) {
            closesocket(client_socket);
            continue;
        }

        // Log server
        printf("Richiesta '%c %s' dal client ip %s\n", request.type, request.city, client_ip);

        // ----------------------------
        // Preparazione risposta
        // ----------------------------
        weather_response_t response;
        response.type = request.type;
        response.value = 0.0f;

        // Validazione tipo
        if (request.type != 't' && request.type != 'h' &&
            request.type != 'w' && request.type != 'p') {

            response.status = STATUS_INVALID;
            response.type = '\0';
        }
        // Validazione città
        else if (!is_supported_city(request.city)) {
            response.status = STATUS_CITY_NOT_AVAILABLE;
            response.type = '\0';
        }
        else {
            response.status = STATUS_OK;

            switch (request.type) {
                case 't': response.value = get_temperature(); break;
                case 'h': response.value = get_humidity();    break;
                case 'w': response.value = get_wind();        break;
                case 'p': response.value = get_pressure();    break;
            }
        }

        // ----------------------------
        // Invio risposta
        // ----------------------------
        send(client_socket, (char*)&response, sizeof(response), 0);

        // ----------------------------
        // Chiusura connessione
        // ----------------------------
        closesocket(client_socket);
    }

    // Mai raggiunto, ma per completezza:
    closesocket(my_socket);
    clearwinsock();
    return 0;
}
