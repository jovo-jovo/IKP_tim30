#include "NitTOZ.h"
#include "Operateri.h"
#include "Zahtev.h"

#include <stdio.h>
#include <stdlib.h>

/* Obradjuje zahtev operatera: Connect, GetActiveAlarms, Acknowledge ili ODJAVA. */
static void obradiZahtev(ParametriTOZ* p, const Zahtev* zahtev)
{
    char* lista = NULL;
    uint32_t duzina = 0;
    Alarm promena;
    int tip;

    switch (zahtev->tip) {
    case PORUKA_CONNECT:
    case PORUKA_GET_ACTIVE_ALARMS:
        if (!alarmi_napraviListu(p->alarmi, &lista, &duzina)) {
            printf("[TOZ] lista alarma nije napravljena\n");
            return;
        }
        if (zahtev->tip == PORUKA_CONNECT) {
            operateri_connect(zahtev, lista, duzina);
        } else {
            operateri_getActiveAlarms(zahtev, lista, duzina);
        }
        free(lista);
        break;

    case PORUKA_ACKNOWLEDGE:
        tip = alarmi_potvrdi(p->alarmi, zahtev->alarmId, &promena);
        if (tip != 0) {
            operateri_posaljiSvima((uint8_t)tip, &promena);
        }
        break;

    case ZAHTEV_ODJAVA:
        operateri_odjava(zahtev);
        break;

    default:
        printf("[TOZ] nepoznat zahtev %u\n", (unsigned)zahtev->tip);
        break;
    }
}

/* Obradjuje merenje po tabeli prelaza i promenu salje svim operaterima. */
static void obradiMerenje(ParametriTOZ* p, const Merenje* merenje)
{
    Alarm promena;
    int tip = alarmi_obradiMerenje(p->alarmi, merenje, &promena);
    if (tip != 0) {
        operateri_posaljiSvima((uint8_t)tip, &promena);
    }
    InterlockedIncrement(p->brojObradjenih);
}

DWORD WINAPI nitTOZ(LPVOID parametar)
{
    ParametriTOZ* p = (ParametriTOZ*)parametar;
    HANDLE objekti[3];
    int radi = 1;

    objekti[0] = p->baferZahteva->semPodaci;
    objekti[1] = p->kraj;
    objekti[2] = p->baferMerenja->semPodaci;

    while (radi) {
        DWORD rezultat = WaitForMultipleObjects(3, objekti, FALSE, INFINITE);
        if (rezultat == WAIT_OBJECT_0) {
            Zahtev zahtev;
            kb_uzmiPosleCekanja(p->baferZahteva, &zahtev);
            obradiZahtev(p, &zahtev);
        } else if (rezultat == WAIT_OBJECT_0 + 1) {
            radi = 0;
        } else if (rezultat == WAIT_OBJECT_0 + 2) {
            Merenje merenje;
            kb_uzmiPosleCekanja(p->baferMerenja, &merenje);
            obradiMerenje(p, &merenje);
        } else {
            printf("[TOZ] WaitForMultipleObjects greska %lu\n", GetLastError());
            radi = 0;
        }
    }

    operateri_odjaviSve();
    return 0;
}
