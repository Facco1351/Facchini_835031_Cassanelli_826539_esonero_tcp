/*
 * protocol.h
 *
 * Definizioni del protocollo condiviso tra client e server
 * per l'applicazione meteo dell'esonero di Reti di Calcolatori (ITPS).
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// -----------------------------
// Parametri di default
// -----------------------------
#define SERVER_PORT 56700      // Porta di default per server e client
#define MAX_CITY_LEN 64        // Lunghezza massima del nome città

// -----------------------------
// Codici di stato della risposta
// -----------------------------
#define STATUS_OK                 0
#define STATUS_CITY_NOT_AVAILABLE 1
#define STATUS_INVALID            2

// -----------------------------
// Struttura richiesta (client -> server)
// -----------------------------
typedef struct {
    char type;                 // 't', 'h', 'w', 'p'
    char city[MAX_CITY_LEN];   // stringa terminata da '\0'
} weather_request_t;

// -----------------------------
// Struttura risposta (server -> client)
// -----------------------------
typedef struct {
    uint32_t status;   // 0 = OK, 1 = città non disponibile, 2 = richiesta non valida
    char type;         // eco del type richiesto ('t','h','w','p'), oppure '\0'
    float value;       // valore del dato meteo
} weather_response_t;

// -----------------------------
// Prototipi funzioni per generare dati meteo
// -----------------------------
float get_temperature(void);   // Range: -10.0  to 40.0 °C
float get_humidity(void);      // Range:  20.0  to 100.0 %
float get_wind(void);          // Range:   0.0  to 100.0 km/h
float get_pressure(void);      // Range: 950.0  to 1050.0 hPa

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H_ */
