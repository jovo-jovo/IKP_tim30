
#ifndef ALARMI_H
#define ALARMI_H

#include <stdint.h>
#include "Protokol.h"
#include "HashMapa.h"

typedef struct {
    HashMapa tacke;              
    HashMapa alarmi;            
    int32_t  sledeciAlarmId;    
    long     brojNepoznatihTacaka;
} Alarmi;

int alarmi_inicijalizuj(Alarmi* a);

int alarmi_ucitajTacke(Alarmi* a, const char* putanja);

int alarmi_dodajTacku(Alarmi* a, int32_t point, double donja, double gornja, double histerezis);

void alarmi_unisti(Alarmi* a);

int alarmi_obradiMerenje(Alarmi* a, const Merenje* merenje, Alarm* promena);

int alarmi_potvrdi(Alarmi* a, int32_t alarmId, Alarm* promena);

int alarmi_napraviListu(const Alarmi* a, char** podaci, uint32_t* duzina);

int alarmi_brojAlarma(const Alarmi* a);

#endif
