#include "Mreza.h"
#include "Protokol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOKALNI_BAFER 256

/* Iskljucuje Nagle algoritam (TCP_NODELAY) da male poruke odmah odu, zbog kasnjenja alarma. */
static void iskljuciNagle(SOCKET s)
{
    BOOL ukljuceno = TRUE;
    if (setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&ukljuceno, sizeof(ukljuceno)) == SOCKET_ERROR) {
        printf("[Mreza] setsockopt(TCP_NODELAY) greska %d\n", WSAGetLastError());
    }
}

int mreza_inicijalizuj(void)
{
    WSADATA podaci;
    int rezultat = WSAStartup(MAKEWORD(2, 2), &podaci);
    if (rezultat != 0) {
        printf("[Mreza] WSAStartup greska %d\n", rezultat);
        return 0;
    }
    return 1;
}

void mreza_zavrsi(void)
{
    WSACleanup();
}

SOCKET mreza_napraviListenSocket(uint16_t port)
{
    struct sockaddr_in adresa;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        printf("[Mreza] socket greska %d\n", WSAGetLastError());
        return INVALID_SOCKET;
    }

    memset(&adresa, 0, sizeof(adresa));
    adresa.sin_family = AF_INET;
    adresa.sin_addr.s_addr = htonl(INADDR_ANY);
    adresa.sin_port = htons(port);

    if (bind(s, (struct sockaddr*)&adresa, sizeof(adresa)) == SOCKET_ERROR) {
        printf("[Mreza] bind na port %u greska %d\n", (unsigned)port, WSAGetLastError());
        closesocket(s);
        return INVALID_SOCKET;
    }
    if (listen(s, SOMAXCONN) == SOCKET_ERROR) {
        printf("[Mreza] listen greska %d\n", WSAGetLastError());
        closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

SOCKET mreza_prihvati(SOCKET listenSocket)
{
    SOCKET s = accept(listenSocket, NULL, NULL);
    if (s == INVALID_SOCKET) {
        printf("[Mreza] accept greska %d\n", WSAGetLastError());
        return INVALID_SOCKET;
    }
    iskljuciNagle(s);
    return s;
}

SOCKET mreza_poveziSe(const char* adresa, uint16_t port)
{
    struct sockaddr_in serverAdresa;
    SOCKET s;

    memset(&serverAdresa, 0, sizeof(serverAdresa));
    serverAdresa.sin_family = AF_INET;
    serverAdresa.sin_port = htons(port);
    if (inet_pton(AF_INET, adresa, &serverAdresa.sin_addr) != 1) {
        printf("[Mreza] neispravna adresa: %s\n", adresa);
        return INVALID_SOCKET;
    }

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        printf("[Mreza] socket greska %d\n", WSAGetLastError());
        return INVALID_SOCKET;
    }
    if (connect(s, (struct sockaddr*)&serverAdresa, sizeof(serverAdresa)) == SOCKET_ERROR) {
        printf("[Mreza] connect na %s:%u greska %d\n", adresa, (unsigned)port, WSAGetLastError());
        closesocket(s);
        return INVALID_SOCKET;
    }
    iskljuciNagle(s);
    return s;
}

int mreza_postaviNeblokirajuci(SOCKET s)
{
    u_long rezim = 1;
    if (ioctlsocket(s, FIONBIO, &rezim) == SOCKET_ERROR) {
        printf("[Mreza] ioctlsocket(FIONBIO) greska %d\n", WSAGetLastError());
        return 0;
    }
    return 1;
}

void mreza_zatvori(SOCKET* s)
{
    if (*s != INVALID_SOCKET) {
        /* Greska shutdown-a se ne ispisuje: listen socket i vec prekinuta veza je uvek vrate. */
        shutdown(*s, SD_SEND);
        closesocket(*s);
        *s = INVALID_SOCKET;
    }
}

int mreza_posaljiSve(SOCKET s, const char* bafer, int duzina)
{
    int poslato = 0;
    while (poslato < duzina) {
        int rezultat = send(s, bafer + poslato, duzina - poslato, 0);
        if (rezultat == SOCKET_ERROR) {
            printf("[Mreza] send greska %d\n", WSAGetLastError());
            return -1;
        }
        poslato += rezultat;
    }
    return 1;
}

int mreza_primiSve(SOCKET s, char* bafer, int duzina)
{
    int primljeno = 0;
    while (primljeno < duzina) {
        int rezultat = recv(s, bafer + primljeno, duzina - primljeno, 0);
        if (rezultat == 0) {
            return 0;   /* druga strana je zatvorila vezu */
        }
        if (rezultat == SOCKET_ERROR) {
            int greska = WSAGetLastError();
            if (greska != WSAECONNRESET) {
                printf("[Mreza] recv greska %d\n", greska);
            }
            return -1;
        }
        primljeno += rezultat;
    }
    return 1;
}

int mreza_posaljiPoruku(SOCKET s, uint8_t tip, const char* podaci, uint32_t duzina)
{
    char lokalni[LOKALNI_BAFER];
    char* bafer = lokalni;
    uint32_t ukupno;
    uint32_t duzinaMrezno;
    int rezultat;

    if (duzina > MAX_DUZINA_PODATAKA) {
        printf("[Mreza] poruka je preduga (%u B)\n", duzina);
        return -1;
    }
    ukupno = ZAGLAVLJE_VELICINA + duzina;
    if (ukupno > LOKALNI_BAFER) {
        bafer = (char*)malloc(ukupno);
        if (bafer == NULL) {
            printf("[Mreza] nema memorije za poruku od %u B\n", ukupno);
            return -1;
        }
    }

    duzinaMrezno = htonl(duzina);
    memcpy(bafer, &duzinaMrezno, 4);
    bafer[4] = (char)tip;
    if (duzina > 0) {
        memcpy(bafer + ZAGLAVLJE_VELICINA, podaci, duzina);
    }

    rezultat = mreza_posaljiSve(s, bafer, (int)ukupno);

    if (bafer != lokalni) {
        free(bafer);
    }
    return rezultat;
}

int mreza_primiPoruku(SOCKET s, uint8_t* tip, char** podaci, uint32_t* duzina)
{
    char zaglavlje[ZAGLAVLJE_VELICINA];
    uint32_t duzinaMrezno;
    uint32_t d;
    char* p = NULL;
    int rezultat;

    *podaci = NULL;
    *duzina = 0;

    rezultat = mreza_primiSve(s, zaglavlje, ZAGLAVLJE_VELICINA);
    if (rezultat != 1) {
        return rezultat;
    }

    memcpy(&duzinaMrezno, zaglavlje, 4);
    d = ntohl(duzinaMrezno);
    if (d > MAX_DUZINA_PODATAKA) {
        printf("[Mreza] primljeno neispravno zaglavlje (duzina %u)\n", d);
        return -1;
    }

    if (d > 0) {
        p = (char*)malloc(d);
        if (p == NULL) {
            printf("[Mreza] nema memorije za poruku od %u B\n", d);
            return -1;
        }
        rezultat = mreza_primiSve(s, p, (int)d);
        if (rezultat != 1) {
            free(p);
            return -1;  /* veza prekinuta usred poruke */
        }
    }

    *tip = (uint8_t)zaglavlje[4];
    *podaci = p;
    *duzina = d;
    return 1;
}
