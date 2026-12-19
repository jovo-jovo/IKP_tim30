#include "Operateri.h"

#include <stdio.h>

#define MAX_ISPISA 100

static long g_brojPoruka[3];
static long g_brojIspisa = 0;

static const char* nazivStanja(uint8_t stanje)
{
    switch (stanje) {
    case STANJE_AKTIVAN_NEPOTVRDJEN: return "aktivan nepotvrdjen";
    case STANJE_AKTIVAN_POTVRDJEN:   return "aktivan potvrdjen";
    case STANJE_NESTAO_NEPOTVRDJEN:  return "nestao nepotvrdjen";
    default:                         return "?";
    }
}

void operateri_connect(const Zahtev* zahtev, const char* lista, uint32_t duzina)
{
    (void)lista;
    printf("[Stub] CONNECT operatera %d, lista alarma %u B\n", zahtev->operaterId, duzina);
}

void operateri_getActiveAlarms(const Zahtev* zahtev, const char* lista, uint32_t duzina)
{
    (void)lista;
    printf("[Stub] GET_ACTIVE_ALARMS operatera %d, lista alarma %u B\n", zahtev->operaterId, duzina);
}

void operateri_odjava(const Zahtev* zahtev)
{
    printf("[Stub] ODJAVA operatera %d\n", zahtev->operaterId);
}

void operateri_posaljiSvima(uint8_t tip, const Alarm* alarm)
{
    const char* naziv = "?";
    if (tip == PORUKA_NOVI_ALARM) {
        g_brojPoruka[0]++;
        naziv = "NOVI_ALARM";
    } else if (tip == PORUKA_PROMENA_STANJA) {
        g_brojPoruka[1]++;
        naziv = "PROMENA_STANJA";
    } else if (tip == PORUKA_BRISANJE_ALARMA) {
        g_brojPoruka[2]++;
        naziv = "BRISANJE_ALARMA";
    }

    if (g_brojIspisa < MAX_ISPISA) {
        g_brojIspisa++;
        printf("[Stub] %-15s alarm %d, tacka %d, vrednost %.2f, %s\n",
               naziv, alarm->alarmId, alarm->point, alarm->vrednost, nazivStanja(alarm->stanje));
        if (g_brojIspisa == MAX_ISPISA) {
            printf("[Stub] dalje se poruke samo broje\n");
        }
    }
}

void operateri_odjaviSve(void)
{
    printf("[Stub] poruke operaterima: novi %ld, promena stanja %ld, brisanje %ld\n",
           g_brojPoruka[0], g_brojPoruka[1], g_brojPoruka[2]);
}
