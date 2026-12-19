#ifndef OPERATERI_H
#define OPERATERI_H

#include <stdint.h>
#include "Protokol.h"
#include "Zahtev.h"

void operateri_connect(const Zahtev* zahtev, const char* lista, uint32_t duzina);

void operateri_getActiveAlarms(const Zahtev* zahtev, const char* lista, uint32_t duzina);

void operateri_odjava(const Zahtev* zahtev);

void operateri_posaljiSvima(uint8_t tip, const Alarm* alarm);

void operateri_odjaviSve(void);

#endif
