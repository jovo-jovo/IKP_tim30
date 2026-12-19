#ifndef ZAHTEV_H
#define ZAHTEV_H

#include <stdint.h>
#include "Protokol.h"

/* Interni tip zahteva: TOP javlja da je operater zatvorio vezu (nije poruka protokola). */
#define ZAHTEV_ODJAVA 100

typedef struct Operater Operater;

/* Zahtev operatera u baferu zahteva (TOP upisuje, TOZ cita). */
typedef struct {
    uint8_t   tip;          /* PORUKA_CONNECT, PORUKA_GET_ACTIVE_ALARMS, PORUKA_ACKNOWLEDGE ili ZAHTEV_ODJAVA */
    int32_t   alarmId;      /* samo za PORUKA_ACKNOWLEDGE */
    int32_t   operaterId;   /* redni broj operatera (za ispis) */
    Operater* operater;     /* struktura operatera; vazi dok TOZ ne obradi njegov ODJAVA */
} Zahtev;

#endif
