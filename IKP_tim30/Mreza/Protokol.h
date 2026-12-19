#ifndef PROTOKOL_H
#define PROTOKOL_H

#include <stdint.h>

#define PORT_RTU            27001   // RTU-ovi salju merenja na ovaj port 
#define PORT_OPERATER       27002   // operateri se povezuju na ovaj port

#define ZAGLAVLJE_VELICINA  5

#define MAX_DUZINA_PODATAKA (16u * 1024u * 1024u)

typedef enum {
    PORUKA_MERENJE            = 1,  

    PORUKA_CONNECT            = 2,  
    PORUKA_GET_ACTIVE_ALARMS  = 3,   
    PORUKA_ACKNOWLEDGE        = 4,   

    PORUKA_LISTA_ALARMA       = 10,  
    PORUKA_NOVI_ALARM         = 11,  
    PORUKA_PROMENA_STANJA     = 12,  
    PORUKA_BRISANJE_ALARMA    = 13  
} TipPoruke;

typedef enum {
    STANJE_AKTIVAN_NEPOTVRDJEN = 1,
    STANJE_AKTIVAN_POTVRDJEN   = 2,
    STANJE_NESTAO_NEPOTVRDJEN  = 3
} StanjeAlarma;

#define MERENJE_VELICINA      20  
#define ALARM_VELICINA        25  
#define ACKNOWLEDGE_VELICINA  4  

typedef struct {
    int32_t point;
    double  vrednost;
    int64_t vremeMerenja;
} Merenje;

typedef struct {
    int32_t alarmId;
    int32_t point;
    double  vrednost;
    uint8_t stanje;       
    int64_t vremeMerenja;
} Alarm;

#endif
