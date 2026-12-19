#include "Mreza.h"
#include "Protokol.h"
#include "Poruke.h"
#include "NitTP.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DUZINA_KOMANDE 64
#define CEKANJE_ZATVARANJA_MS 5000

/* Connect(): prijava operatera; server odmah salje sve aktivne i nepotvrdjene alarme. */
static int connectOperater(SOCKET s)
{
    return mreza_posaljiPoruku(s, PORUKA_CONNECT, NULL, 0) == 1;
}

/* GetActiveAlarms(): server ponovo salje celu listu alarma. */
static int getActiveAlarms(SOCKET s)
{
    return mreza_posaljiPoruku(s, PORUKA_GET_ACTIVE_ALARMS, NULL, 0) == 1;
}

/* Acknowledge(alarmId): potvrda alarma; promenu stanja dobijaju svi operateri. */
static int acknowledge(SOCKET s, int32_t alarmId)
{
    char podaci[ACKNOWLEDGE_VELICINA];
    poruke_upisiU32(podaci, (uint32_t)alarmId);
    return mreza_posaljiPoruku(s, PORUKA_ACKNOWLEDGE, podaci, ACKNOWLEDGE_VELICINA) == 1;
}

/* Ispisuje komande operatera. */
static void ispisiPomoc(void)
{
    printf("Komande: get = lista aktivnih alarma, ack <alarmId> = potvrdi alarm, kraj = odjava\n");
}

/* Interaktivni rad: komande korisnika dok ne unese kraj ili server ne zatvori vezu. */
static void radiInteraktivno(SOCKET s, HANDLE nit)
{
    char komanda[MAX_DUZINA_KOMANDE];

    ispisiPomoc();
    while (fgets(komanda, sizeof(komanda), stdin) != NULL) {
        int alarmId;
        if (WaitForSingleObject(nit, 0) == WAIT_OBJECT_0) {
            break;      /* server je zatvorio vezu */
        }
        if (strncmp(komanda, "kraj", 4) == 0) {
            break;
        }
        if (strncmp(komanda, "get", 3) == 0) {
            if (!getActiveAlarms(s)) break;
        } else if (strncmp(komanda, "ack", 3) == 0 && sscanf_s(komanda + 3, "%d", &alarmId) == 1) {
            if (!acknowledge(s, alarmId)) break;
        } else if (komanda[0] != '\n') {
            ispisiPomoc();
        }
    }
}

/* Operater.exe [adresa] [trajanjeS]: povezuje se, salje Connect(), pa radi interaktivno ili trajanjeS sekundi bez ispisa. */
int main(int argc, char* argv[])
{
    const char* adresa = (argc > 1) ? argv[1] : "127.0.0.1";
    int trajanjeS = (argc > 2) ? atoi(argv[2]) : 0;
    SOCKET s;
    HANDLE nit;
    ParametriTP parametri;

    if (trajanjeS < 0) {
        printf("Upotreba: Operater.exe [adresa] [trajanjeS]\n"
               "  trajanjeS > 0: rad bez ispisa pojedinacnih poruka (stress test), posle toga ispis kasnjenja\n");
        return 1;
    }
    if (!mreza_inicijalizuj()) {
        return 1;
    }
    s = mreza_poveziSe(adresa, PORT_OPERATER);
    if (s == INVALID_SOCKET) {
        mreza_zavrsi();
        return 1;
    }

    if (!tp_inicijalizuj(&parametri, s, trajanjeS > 0)) {
        mreza_zatvori(&s);
        mreza_zavrsi();
        return 1;
    }
    nit = CreateThread(NULL, 0, nitTP, &parametri, 0, NULL);
    if (nit == NULL) {
        printf("[Operater] CreateThread(TP) greska %lu\n", GetLastError());
        tp_unisti(&parametri);
        mreza_zatvori(&s);
        mreza_zavrsi();
        return 1;
    }

    if (!connectOperater(s)) {
        printf("[Operater] Connect() nije poslat\n");
    } else if (trajanjeS > 0) {
        printf("[Operater] povezan na %s, radi %d s\n", adresa, trajanjeS);
        WaitForSingleObject(nit, (DWORD)trajanjeS * 1000);
    } else {
        printf("[Operater] povezan na %s\n", adresa);
        radiInteraktivno(s, nit);
    }

    /* Odjava: "vise ne saljem"; server zatvori vezu, pa TP sama zavrsi. */
    shutdown(s, SD_SEND);
    if (WaitForSingleObject(nit, CEKANJE_ZATVARANJA_MS) == WAIT_TIMEOUT) {
        closesocket(s);             /* server ne odgovara: zatvaranje prekida recv u TP */
        s = INVALID_SOCKET;
        WaitForSingleObject(nit, INFINITE);
    }
    CloseHandle(nit);
    if (s != INVALID_SOCKET) {
        closesocket(s);
    }

    tp_ispisiStatistiku(&parametri);
    tp_unisti(&parametri);
    mreza_zavrsi();
    return 0;
}
