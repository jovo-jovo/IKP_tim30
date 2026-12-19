#include "NitTOP.h"
#include "Operateri.h"
#include "Protokol.h"
#include "Poruke.h"
#include "Zahtev.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SELECT_TIMEOUT_MS 100

/* Najduza poruka od operatera je ACKNOWLEDGE (zaglavlje + alarmId); bafer prima i vise poruka odjednom. */
#define BAFER_OPERATERA 256

#define VEZA_OK        1
#define VEZA_ZATVORENA 0
#define VEZA_KRAJ     -1

typedef struct {
    SOCKET    socket;
    Operater* operater;
    char      bafer[BAFER_OPERATERA];
    int       popunjeno;
} VezaOperatera;

/* Upisuje ODJAVA za operatera. Ceka bez dogadjaja za kraj, jer TOZ radi dok TOP ne zavrsi. */
static void posaljiOdjavu(ParametriTOP* p, VezaOperatera* veza)
{
    Zahtev zahtev;
    memset(&zahtev, 0, sizeof(zahtev));
    zahtev.tip = ZAHTEV_ODJAVA;
    zahtev.operaterId = veza->operater->id;
    zahtev.operater = veza->operater;
    kb_upisi(p->baferZahteva, &zahtev, NULL);
    veza->operater = NULL;
    veza->socket = INVALID_SOCKET;      /* socket zatvara TOZ posle odjave */
}

/* Proverava da li tip i duzina odgovaraju poruci koju operater sme da posalje. */
static int ispravanZahtev(uint8_t tip, uint32_t duzina)
{
    switch (tip) {
    case PORUKA_CONNECT:
    case PORUKA_GET_ACTIVE_ALARMS:
        return duzina == 0;
    case PORUKA_ACKNOWLEDGE:
        return duzina == ACKNOWLEDGE_VELICINA;
    default:
        return 0;
    }
}

/* Prima sve sto je stiglo od operatera i upisuje cele zahteve u bafer zahteva. */
static int primiOdOperatera(ParametriTOP* p, VezaOperatera* veza)
{
    int pozicija = 0;
    int primljeno = recv(veza->socket, veza->bafer + veza->popunjeno, BAFER_OPERATERA - veza->popunjeno, 0);

    if (primljeno == 0) {
        return VEZA_ZATVORENA;
    }
    if (primljeno == SOCKET_ERROR) {
        int greska = WSAGetLastError();
        if (greska != WSAECONNRESET && greska != WSAESHUTDOWN && greska != WSAECONNABORTED) {
            printf("[TOP] recv greska %d\n", greska);
        }
        return VEZA_ZATVORENA;
    }
    veza->popunjeno += primljeno;

    while (veza->popunjeno - pozicija >= ZAGLAVLJE_VELICINA) {
        const char* poruka = veza->bafer + pozicija;
        uint32_t duzina = poruke_citajU32(poruka);
        uint8_t tip = (uint8_t)poruka[4];
        Zahtev zahtev;

        if (!ispravanZahtev(tip, duzina)) {
            printf("[TOP] neispravna poruka od operatera %d (tip %u, duzina %u), veza se zatvara\n",
                   veza->operater->id, (unsigned)tip, duzina);
            return VEZA_ZATVORENA;
        }
        if ((uint32_t)(veza->popunjeno - pozicija) < ZAGLAVLJE_VELICINA + duzina) {
            break;
        }

        memset(&zahtev, 0, sizeof(zahtev));
        zahtev.tip = tip;
        zahtev.operaterId = veza->operater->id;
        zahtev.operater = veza->operater;
        if (tip == PORUKA_ACKNOWLEDGE) {
            zahtev.alarmId = (int32_t)poruke_citajU32(poruka + ZAGLAVLJE_VELICINA);
        }
        pozicija += ZAGLAVLJE_VELICINA + (int)duzina;

        if (!kb_upisi(p->baferZahteva, &zahtev, p->kraj)) {
            return VEZA_KRAJ;
        }
    }

    if (pozicija > 0) {
        memmove(veza->bafer, veza->bafer + pozicija, (size_t)(veza->popunjeno - pozicija));
        veza->popunjeno -= pozicija;
    }
    return VEZA_OK;
}

/* Prihvata novog operatera i pravi njegovu strukturu (izlazni bafer i nit TS). */
static void prihvatiOperatera(ParametriTOP* p, VezaOperatera* veze, int* brojVeza, int32_t* sledeciId)
{
    Operater* op;
    SOCKET novi = mreza_prihvati(p->listenSocket);
    if (novi == INVALID_SOCKET) {
        return;
    }
    if (*brojVeza >= MAX_OPERATERA) {
        printf("[TOP] previse operatera, veza se odbija\n");
        mreza_zatvori(&novi);
        return;
    }
    op = operateri_napravi(novi, *sledeciId);
    if (op == NULL) {
        mreza_zatvori(&novi);
        return;
    }
    (*sledeciId)++;
    veze[*brojVeza].socket = novi;
    veze[*brojVeza].operater = op;
    veze[*brojVeza].popunjeno = 0;
    (*brojVeza)++;
}

DWORD WINAPI nitTOP(LPVOID parametar)
{
    ParametriTOP* p = (ParametriTOP*)parametar;
    VezaOperatera* veze;
    int brojVeza = 0;
    int32_t sledeciId = 1;
    int radi = 1;
    int i;

    veze = (VezaOperatera*)malloc(MAX_OPERATERA * sizeof(VezaOperatera));
    if (veze == NULL) {
        printf("[TOP] nema memorije\n");
        return 1;
    }

    while (radi && WaitForSingleObject(p->kraj, 0) == WAIT_TIMEOUT) {
        fd_set citanje;
        struct timeval timeout;
        int spremno;

        FD_ZERO(&citanje);
        FD_SET(p->listenSocket, &citanje);
        for (i = 0; i < brojVeza; i++) {
            FD_SET(veze[i].socket, &citanje);
        }
        timeout.tv_sec = 0;
        timeout.tv_usec = SELECT_TIMEOUT_MS * 1000;

        spremno = select(0, &citanje, NULL, NULL, &timeout);
        if (spremno == SOCKET_ERROR) {
            printf("[TOP] select greska %d\n", WSAGetLastError());
            break;
        }
        if (spremno == 0) {
            continue;
        }

        if (FD_ISSET(p->listenSocket, &citanje)) {
            prihvatiOperatera(p, veze, &brojVeza, &sledeciId);
        }

        i = 0;
        while (i < brojVeza) {
            int rezultat;
            if (!FD_ISSET(veze[i].socket, &citanje)) {
                i++;
                continue;
            }
            rezultat = primiOdOperatera(p, &veze[i]);
            if (rezultat == VEZA_KRAJ) {
                radi = 0;
                break;
            }
            if (rezultat == VEZA_ZATVORENA) {
                posaljiOdjavu(p, &veze[i]);
                if (i != brojVeza - 1) {
                    veze[i] = veze[brojVeza - 1];
                }
                brojVeza--;
                continue;
            }
            i++;
        }
    }

    /* Gasenje: ODJAVA za sve operatere, TOZ ih obradi pre nego sto zavrsi. */
    for (i = 0; i < brojVeza; i++) {
        posaljiOdjavu(p, &veze[i]);
    }
    free(veze);
    return 0;
}
