#ifndef MREZA_H
#define MREZA_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdint.h>

#pragma comment(lib, "Ws2_32.lib")

int mreza_inicijalizuj(void);

void mreza_zavrsi(void);

SOCKET mreza_napraviListenSocket(uint16_t port);

SOCKET mreza_prihvati(SOCKET listenSocket);

SOCKET mreza_poveziSe(const char* adresa, uint16_t port);

int mreza_postaviNeblokirajuci(SOCKET s);

void mreza_zatvori(SOCKET* s);

int mreza_posaljiSve(SOCKET s, const char* bafer, int duzina);

int mreza_primiSve(SOCKET s, char* bafer, int duzina);

int mreza_posaljiPoruku(SOCKET s, uint8_t tip, const char* podaci, uint32_t duzina);

int mreza_primiPoruku(SOCKET s, uint8_t* tip, char** podaci, uint32_t* duzina);

#endif
