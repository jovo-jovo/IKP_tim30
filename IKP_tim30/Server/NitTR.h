#ifndef NIT_TR_H
#define NIT_TR_H

#include "Mreza.h"
#include "KruzniBafer.h"

/* Listen socket + RTU-ovi moraju da stanu u jedan fd_set (FD_SETSIZE = 64). */
#define MAX_RTU 60

typedef struct {
    SOCKET         listenSocket;
    KruzniBafer*   baferMerenja;
    HANDLE         kraj;            /* dogadjaj za kraj (postavlja main) */
    volatile LONG* brojPrimljenih;  /* brojac primljenih merenja (za ispis) */
} ParametriTR;

/*
 * Nit TR: prihvata RTU-ove i prima merenja. Jednim select-om prati listen socket i sockete svih
 * RTU-ova; za svaki RTU cuva poruku koja je stigla delimicno. Svako merenje upisuje u bafer merenja;
 * kada je bafer pun, ceka i ne cita sockete, pa TCP kontrola toka uspori RTU-ove.
 * Zavrsava kada se postavi dogadjaj za kraj i zatvara sockete RTU-ova.
 * parametar - pokazivac na ParametriTR (vlasnik je main)
 * Vraca: 0 kada nit zavrsi normalno, 1 ako nema memorije.
 */
DWORD WINAPI nitTR(LPVOID parametar);

#endif
