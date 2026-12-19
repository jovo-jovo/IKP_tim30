#ifndef NIT_TOP_H
#define NIT_TOP_H

#include "Mreza.h"
#include "KruzniBafer.h"

/* Listen socket + operateri moraju da stanu u jedan fd_set (FD_SETSIZE = 64). */
#define MAX_OPERATERA 60

typedef struct {
    SOCKET       listenSocket;
    KruzniBafer* baferZahteva;
    HANDLE       kraj;          /* dogadjaj za kraj (postavlja main) */
} ParametriTOP;

/*
 * Nit TOP: prihvata operatere i prima njihove zahteve (Connect, GetActiveAlarms, Acknowledge).
 * Jednim select-om prati listen socket i sockete svih operatera. Za novog operatera pravi
 * strukturu sa niti TS. Svaki zahtev, i ODJAVA kada operater zatvori vezu, upisuje u bafer zahteva.
 * Kada se postavi dogadjaj za kraj, upise ODJAVA za sve operatere i zavrsi.
 * parametar - pokazivac na ParametriTOP (vlasnik je main)
 * Vraca: 0 kada nit zavrsi normalno, 1 ako nema memorije.
 */
DWORD WINAPI nitTOP(LPVOID parametar);

#endif
