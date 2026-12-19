#ifndef ZAHTEV_H
#define ZAHTEV_H

#include <stdint.h>
#include "Protokol.h"

#define ZAHTEV_ODJAVA 100

typedef struct Operater Operater;

typedef struct {
    uint8_t   tip;         
    int32_t   alarmId;      
    int32_t   operaterId;  
    Operater* operater;    
} Zahtev;

#endif