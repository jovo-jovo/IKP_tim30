#include "NitTR.h"
#include "Protokol.h"
#include "Poruke.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SELECT_TIMEOUT_MS 100

#define VELICINA_MERENJA_NA_MREZI (ZAGLAVLJE_VELICINA + MERENJE_VELICINA)

#define BAFER_RTU 4096

#define RTU_OK         1
#define RTU_ZATVOREN   0
#define RTU_KRAJ      -1

typedef struct {
    SOCKET socket;
    char   bafer[BAFER_RTU];
    int    popunjeno;
} VezaRtu;

/* Prima sto je stiglo od RTU-a i cela merenja upisuje u bafer merenja; ostatak poruke cuva za sledeci recv. */
static int primiOdRtu(VezaRtu* veza, ParametriTR* p)
{
    int pozicija = 0;
    int primljeno = recv(veza->socket, veza->bafer + veza->popunjeno, BAFER_RTU - veza->popunjeno, 0);

    if (primljeno == 0) {
        return RTU_ZATVOREN;
    }
    if (primljeno == SOCKET_ERROR) {
        int greska = WSAGetLastError();
        if (greska == WSAEWOULDBLOCK) {
            return RTU_OK;
        }
        if (greska != WSAECONNRESET) {
            printf("[TR] recv greska %d\n", greska);
        }
        return RTU_ZATVOREN;
    }
    veza->popunjeno += primljeno;

    while (veza->popunjeno - pozicija >= ZAGLAVLJE_VELICINA) {
        const char* poruka = veza->bafer + pozicija;
        uint32_t duzina = poruke_citajU32(poruka);
        uint8_t tip = (uint8_t)poruka[4];
        Merenje merenje;

        if (tip != PORUKA_MERENJE || duzina != MERENJE_VELICINA) {
            printf("[TR] neispravna poruka od RTU-a (tip %u, duzina %u), veza se zatvara\n",
                   (unsigned)tip, duzina);
            return RTU_ZATVOREN;
        }
        if (veza->popunjeno - pozicija < VELICINA_MERENJA_NA_MREZI) {
            break;
        }

        poruke_citajMerenje(poruka + ZAGLAVLJE_VELICINA, &merenje);
        pozicija += VELICINA_MERENJA_NA_MREZI;

        if (!kb_upisi(p->baferMerenja, &merenje, p->kraj)) {
            return RTU_KRAJ;
        }
        InterlockedIncrement(p->brojPrimljenih);
    }

    if (pozicija > 0) {
        memmove(veza->bafer, veza->bafer + pozicija, (size_t)(veza->popunjeno - pozicija));
        veza->popunjeno -= pozicija;
    }
    return RTU_OK;
}

/* Prihvata novi RTU i dodaje ga u niz veza koje prati select. */
static void prihvatiRtu(ParametriTR* p, VezaRtu* veze, int* brojRtu)
{
    SOCKET novi = mreza_prihvati(p->listenSocket);
    if (novi == INVALID_SOCKET) {
        return;
    }
    if (*brojRtu >= MAX_RTU) {
        printf("[TR] previse RTU-ova, veza se odbija\n");
        mreza_zatvori(&novi);
        return;
    }
    if (!mreza_postaviNeblokirajuci(novi)) {
        mreza_zatvori(&novi);
        return;
    }
    veze[*brojRtu].socket = novi;
    veze[*brojRtu].popunjeno = 0;
    (*brojRtu)++;
    printf("[TR] povezan RTU (ukupno %d)\n", *brojRtu);
}

DWORD WINAPI nitTR(LPVOID parametar)
{
    ParametriTR* p = (ParametriTR*)parametar;
    VezaRtu* veze;
    int brojRtu = 0;
    int radi = 1;
    int i;

    veze = (VezaRtu*)malloc(MAX_RTU * sizeof(VezaRtu));
    if (veze == NULL) {
        printf("[TR] nema memorije\n");
        return 1;
    }

    while (radi && WaitForSingleObject(p->kraj, 0) == WAIT_TIMEOUT) {
        fd_set citanje;
        struct timeval timeout;
        int spremno;

        FD_ZERO(&citanje);
        FD_SET(p->listenSocket, &citanje);
        for (i = 0; i < brojRtu; i++) {
            FD_SET(veze[i].socket, &citanje);
        }
        timeout.tv_sec = 0;
        timeout.tv_usec = SELECT_TIMEOUT_MS * 1000;

        spremno = select(0, &citanje, NULL, NULL, &timeout);
        if (spremno == SOCKET_ERROR) {
            printf("[TR] select greska %d\n", WSAGetLastError());
            break;
        }
        if (spremno == 0) {
            continue;
        }

        if (FD_ISSET(p->listenSocket, &citanje)) {
            prihvatiRtu(p, veze, &brojRtu);
        }

        i = 0;
        while (i < brojRtu) {
            int rezultat;
            if (!FD_ISSET(veze[i].socket, &citanje)) {
                i++;
                continue;
            }
            rezultat = primiOdRtu(&veze[i], p);
            if (rezultat == RTU_KRAJ) {
                radi = 0;
                break;
            }
            if (rezultat == RTU_ZATVOREN) {
                mreza_zatvori(&veze[i].socket);
                if (i != brojRtu - 1) {
                    veze[i] = veze[brojRtu - 1];
                }
                brojRtu--;
                printf("[TR] RTU se odjavio (ostalo %d)\n", brojRtu);
                continue;
            }
            i++;
        }
    }

    for (i = 0; i < brojRtu; i++) {
        mreza_zatvori(&veze[i].socket);
    }
    free(veze);
    return 0;
}
