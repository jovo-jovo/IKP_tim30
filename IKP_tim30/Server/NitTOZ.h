#ifndef NIT_TOZ_H
#define NIT_TOZ_H

#include "KruzniBafer.h"
#include "Alarmi.h"

typedef struct {
    KruzniBafer*   baferZahteva;
    KruzniBafer*   baferMerenja;
    HANDLE         kraj;            /* dogadjaj za kraj TOZ (main ga postavlja posle zavrsetka TR i TOP) */
    Alarmi*        alarmi;
    volatile LONG* brojObradjenih;  /* brojac obradjenih merenja (za ispis) */
} ParametriTOZ;

/*
 * Nit TOZ: jedina obradjuje zahteve i menja alarme i listu operatera, pa im ne treba zakljucavanje.
 * Ceka na bafer zahteva i bafer merenja jednim WaitForMultipleObjects; bafer zahteva je prvi u nizu,
 * pa zahtevi operatera imaju prednost nad merenjima. Svaku promenu alarma salje svim operaterima.
 * Pre zavrsetka oslobadja operatere koji su ostali u listi.
 * parametar - pokazivac na ParametriTOZ (vlasnik je main)
 * Vraca: 0.
 */
DWORD WINAPI nitTOZ(LPVOID parametar);

#endif
