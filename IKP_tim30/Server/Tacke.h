#ifndef TACKE_H
#define TACKE_H

#include <stdint.h>
#include "Protokol.h"
#include "HashMapa.h"

typedef struct {
    int32_t point;
    double  donja;
    double  gornja;
    double  histerezis;
    Alarm*  alarm;
} Tacka;

int tacke_proveriGranice(double donja, double gornja, double histerezis);

int tacke_ucitaj(const char* putanja, HashMapa* tacke);

void tacke_oslobodi(HashMapa* tacke);

#endif
