#ifndef PORUKE_H
#define PORUKE_H

#include <stdint.h>
#include "Protokol.h"

void poruke_upisiU32(char* bafer, uint32_t vrednost);

uint32_t poruke_citajU32(const char* bafer);

void poruke_upisiU64(char* bafer, uint64_t vrednost);

uint64_t poruke_citajU64(const char* bafer);

void poruke_upisiDouble(char* bafer, double vrednost);

double poruke_citajDouble(const char* bafer);

void poruke_upisiMerenje(char* bafer, const Merenje* merenje);

void poruke_citajMerenje(const char* bafer, Merenje* merenje);

void poruke_upisiAlarm(char* bafer, const Alarm* alarm);

void poruke_citajAlarm(const char* bafer, Alarm* alarm);

uint32_t poruke_velicinaListe(uint32_t brojAlarma);

#endif
