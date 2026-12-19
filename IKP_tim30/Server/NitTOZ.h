#ifndef NIT_TOZ_H
#define NIT_TOZ_H

#include "KruzniBafer.h"
#include "Alarmi.h"

typedef struct {
    KruzniBafer*   baferZahteva;
    KruzniBafer*   baferMerenja;
    HANDLE         kraj;
    Alarmi*        alarmi;
    volatile LONG* brojObradjenih;
} ParametriTOZ;

DWORD WINAPI nitTOZ(LPVOID parametar);

#endif
