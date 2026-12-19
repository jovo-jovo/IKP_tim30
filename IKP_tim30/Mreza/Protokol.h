#ifndef PROTOKOL_H
#define PROTOKOL_H

#include <stdint.h>

/*
 * Aplikativni protokol nad TCP-om. Svaka poruka: [duzina podataka 4 B][tip 1 B][podaci],
 * sve visebajtne vrednosti u mreznom redosledu bajtova (dizajn, Dopune 7: format poruka).
 */

#define PORT_RTU            27001   // RTU-ovi salju merenja na ovaj port
#define PORT_OPERATER       27002   // operateri se povezuju na ovaj port

#define ZAGLAVLJE_VELICINA  5       /* duzina (4 B) + tip (1 B) */

#define MAX_DUZINA_PODATAKA (16u * 1024u * 1024u)   /* zastita od neispravnog zaglavlja */

/* Tipovi poruka. */
typedef enum {
    PORUKA_MERENJE            = 1,   /* RTU -> server: SendMeasurement(point, value) */

    PORUKA_CONNECT            = 2,   /* operater -> server: Connect() */
    PORUKA_GET_ACTIVE_ALARMS  = 3,   /* operater -> server: GetActiveAlarms() */
    PORUKA_ACKNOWLEDGE        = 4,   /* operater -> server: Acknowledge(alarmId) */

    PORUKA_LISTA_ALARMA       = 10,  /* server -> operater: broj alarma, pa svi alarmi */
    PORUKA_NOVI_ALARM         = 11,  /* server -> operater: alarm */
    PORUKA_PROMENA_STANJA     = 12,  /* server -> operater: alarm */
    PORUKA_BRISANJE_ALARMA    = 13   /* server -> operater: alarm */
} TipPoruke;

/* Stanja alarma na listi. Alarm koji je i nestao i potvrdjen brise se sa liste. */
typedef enum {
    STANJE_AKTIVAN_NEPOTVRDJEN = 1,
    STANJE_AKTIVAN_POTVRDJEN   = 2,
    STANJE_NESTAO_NEPOTVRDJEN  = 3
} StanjeAlarma;

#define MERENJE_VELICINA      20    /* point 4 + vrednost 8 + vremeMerenja 8 */
#define ALARM_VELICINA        25    /* alarmId 4 + point 4 + vrednost 8 + stanje 1 + vremeMerenja 8 */
#define ACKNOWLEDGE_VELICINA  4     /* alarmId */

/* Merenje koje RTU salje serveru. vremeMerenja je QueryPerformanceCounter pri slanju (za kasnjenje). */
typedef struct {
    int32_t point;
    double  vrednost;
    int64_t vremeMerenja;
} Merenje;

/* Alarm: vrednost i vremeMerenja su od merenja koje je izazvalo poslednju promenu. */
typedef struct {
    int32_t alarmId;
    int32_t point;
    double  vrednost;
    uint8_t stanje;         /* StanjeAlarma */
    int64_t vremeMerenja;
} Alarm;

#endif
