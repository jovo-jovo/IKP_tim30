#ifndef NIT_TR_H
#define NIT_TR_H

#include "Mreza.h"
#include "KruzniBafer.h"

#define MAX_RTU 60

typedef struct {
    SOCKET         listenSocket;
    KruzniBafer*   baferMerenja;
    HANDLE         kraj;
    volatile LONG* brojPrimljenih;
} ParametriTR;

DWORD WINAPI nitTR(LPVOID parametar);

#endif
