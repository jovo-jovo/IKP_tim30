#include "Mreza.h"
#include "KruzniBafer.h"
#include "Protokol.h"
#include "Zahtev.h"
#include "Alarmi.h"
#include "NitTR.h"
#include "NitTOZ.h"
#include "NitTOP.h"
#include "Operateri.h"

#include <stdio.h>
#include <conio.h>

#define KAPACITET_BAFERA_MERENJA  16384
#define KAPACITET_BAFERA_ZAHTEVA  1024
#define PERIOD_ISPISA_MS          1000

/* Glavna nit dok server radi: jednom u sekundi ispisuje stanje, a na ENTER ili q se vraca (gasenje). */
static void radiDoKraja(volatile LONG* brojPrimljenih, volatile LONG* brojObradjenih,
                        KruzniBafer* baferMerenja, Alarmi* alarmi)
{
    LONG prethodnoObradjeno = 0;
    LONG prethodnoPrimljeno = 0;

    for (;;) {
        LONG primljeno, obradjeno;
        Sleep(PERIOD_ISPISA_MS);

        primljeno = InterlockedCompareExchange(brojPrimljenih, 0, 0);
        obradjeno = InterlockedCompareExchange(brojObradjenih, 0, 0);
        if (primljeno != prethodnoPrimljeno || obradjeno != prethodnoObradjeno) {
            printf("[Server] primljeno %ld, obradjeno %ld (%ld/s), u baferu %d, alarma %d, operatera %d\n",
                   primljeno, obradjeno, obradjeno - prethodnoObradjeno,
                   kb_broj(baferMerenja), alarmi_brojAlarma(alarmi), operateri_broj());
            prethodnoPrimljeno = primljeno;
            prethodnoObradjeno = obradjeno;
        }

        if (_kbhit()) {
            int taster = _getch();
            if (taster == '\r' || taster == 'q' || taster == 'Q') {
                return;
            }
        }
    }
}

/* Server.exe [tacke.txt]: ucitava tacke, pokrece TR, TOP i TOZ, a na komandu uredno gasi sve niti. */
int main(int argc, char* argv[])
{
    const char* putanjaTacaka = (argc > 1) ? argv[1] : "tacke.txt";
    Alarmi alarmi;
    KruzniBafer baferMerenja, baferZahteva;
    HANDLE kraj = NULL;         /* kraj za TR i TOP */
    HANDLE krajTOZ = NULL;      /* kraj za TOZ, tek kada TR i TOP zavrse */
    HANDLE nitTozHandle = NULL;
    HANDLE niti[2] = { NULL, NULL };    /* TR, TOP */
    SOCKET listenRtu = INVALID_SOCKET;
    SOCKET listenOperater = INVALID_SOCKET;
    volatile LONG brojPrimljenih = 0;
    volatile LONG brojObradjenih = 0;
    ParametriTR parametriTR;
    ParametriTOZ parametriTOZ;
    ParametriTOP parametriTOP;
    int imaAlarme = 0, imaMrezu = 0, imaBaferMerenja = 0, imaBaferZahteva = 0;
    int brojTacaka;
    int izlazniKod = 1;

    printf("SCADA alarm server\n");

    if (!alarmi_inicijalizuj(&alarmi)) {
        goto ciscenje;
    }
    imaAlarme = 1;
    brojTacaka = alarmi_ucitajTacke(&alarmi, putanjaTacaka);
    if (brojTacaka < 0) {
        printf("[Server] tacke nisu ucitane, server se ne pokrece\n");
        goto ciscenje;
    }
    printf("[Server] ucitano %d tacaka iz %s\n", brojTacaka, putanjaTacaka);

    if (!mreza_inicijalizuj()) {
        goto ciscenje;
    }
    imaMrezu = 1;
    if (!kb_inicijalizuj(&baferMerenja, KAPACITET_BAFERA_MERENJA, sizeof(Merenje))) {
        goto ciscenje;
    }
    imaBaferMerenja = 1;
    if (!kb_inicijalizuj(&baferZahteva, KAPACITET_BAFERA_ZAHTEVA, sizeof(Zahtev))) {
        goto ciscenje;
    }
    imaBaferZahteva = 1;
    operateri_inicijalizuj();
    kraj = CreateEvent(NULL, TRUE, FALSE, NULL);
    krajTOZ = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (kraj == NULL || krajTOZ == NULL) {
        printf("[Server] CreateEvent greska %lu\n", GetLastError());
        goto ciscenje;
    }
    listenRtu = mreza_napraviListenSocket(PORT_RTU);
    if (listenRtu == INVALID_SOCKET) {
        goto ciscenje;
    }
    listenOperater = mreza_napraviListenSocket(PORT_OPERATER);
    if (listenOperater == INVALID_SOCKET) {
        goto ciscenje;
    }

    parametriTR.listenSocket = listenRtu;
    parametriTR.baferMerenja = &baferMerenja;
    parametriTR.kraj = kraj;
    parametriTR.brojPrimljenih = &brojPrimljenih;

    parametriTOZ.baferZahteva = &baferZahteva;
    parametriTOZ.baferMerenja = &baferMerenja;
    parametriTOZ.kraj = krajTOZ;
    parametriTOZ.alarmi = &alarmi;
    parametriTOZ.brojObradjenih = &brojObradjenih;

    parametriTOP.listenSocket = listenOperater;
    parametriTOP.baferZahteva = &baferZahteva;
    parametriTOP.kraj = kraj;

    nitTozHandle = CreateThread(NULL, 0, nitTOZ, &parametriTOZ, 0, NULL);
    if (nitTozHandle == NULL) {
        printf("[Server] CreateThread(TOZ) greska %lu\n", GetLastError());
        goto ciscenje;
    }
    niti[0] = CreateThread(NULL, 0, nitTR, &parametriTR, 0, NULL);
    if (niti[0] == NULL) {
        printf("[Server] CreateThread(TR) greska %lu\n", GetLastError());
        goto ciscenje;
    }
    niti[1] = CreateThread(NULL, 0, nitTOP, &parametriTOP, 0, NULL);
    if (niti[1] == NULL) {
        printf("[Server] CreateThread(TOP) greska %lu\n", GetLastError());
        goto ciscenje;
    }

    printf("[Server] radi. RTU port %d, operater port %d. Za kraj pritisni ENTER ili q.\n",
           PORT_RTU, PORT_OPERATER);
    radiDoKraja(&brojPrimljenih, &brojObradjenih, &baferMerenja, &alarmi);
    izlazniKod = 0;

ciscenje:
    /* Redosled gasenja: TR i TOP zavrse (TOP upise ODJAVA za sve operatere), pa TOZ obradi
     * odjave (zaustavi sve TS niti) i zavrsi. Nijedna nit se ne prekida nasilno. */
    if (kraj != NULL) {
        SetEvent(kraj);
    }
    if (niti[0] != NULL) {
        WaitForSingleObject(niti[0], INFINITE);
        CloseHandle(niti[0]);
    }
    if (niti[1] != NULL) {
        WaitForSingleObject(niti[1], INFINITE);
        CloseHandle(niti[1]);
    }
    if (krajTOZ != NULL) {
        SetEvent(krajTOZ);
    }
    if (nitTozHandle != NULL) {
        WaitForSingleObject(nitTozHandle, INFINITE);
        CloseHandle(nitTozHandle);
    }

    if (izlazniKod == 0) {
        printf("[Server] kraj: primljeno %ld, obradjeno %ld, neobradjeno u baferu %d, "
               "alarma %d, merenja za nepoznate tacke %ld\n",
               brojPrimljenih, brojObradjenih, kb_broj(&baferMerenja),
               alarmi_brojAlarma(&alarmi), alarmi.brojNepoznatihTacaka);
    }

    mreza_zatvori(&listenRtu);
    mreza_zatvori(&listenOperater);
    if (kraj != NULL) CloseHandle(kraj);
    if (krajTOZ != NULL) CloseHandle(krajTOZ);
    if (imaBaferZahteva) kb_unisti(&baferZahteva);
    if (imaBaferMerenja) kb_unisti(&baferMerenja);
    if (imaMrezu) mreza_zavrsi();
    if (imaAlarme) alarmi_unisti(&alarmi);

    printf("[Server] ugasen\n");
    return izlazniKod;
}
