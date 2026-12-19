#include "ProsirivBafer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Prepisuje elemente iz kruznog rasporeda u nov niz, od indeksa 0. Poziva se unutar kriticne sekcije. */
static void prepisi(ProsirivBafer* pb, char* novi)
{
    size_t vel = (size_t)pb->velicinaElementa;
    int doKraja = pb->kapacitet - pb->glava;
    if (pb->broj <= doKraja) {
        memcpy(novi, pb->podaci + (size_t)pb->glava * vel, (size_t)pb->broj * vel);
    } else {
        memcpy(novi, pb->podaci + (size_t)pb->glava * vel, (size_t)doKraja * vel);
        memcpy(novi + (size_t)doKraja * vel, pb->podaci, (size_t)(pb->broj - doKraja) * vel);
    }
}

/* Skida element sa pocetka. Poziva se unutar kriticne sekcije, kada je broj > 0. */
static void skini(ProsirivBafer* pb, void* element)
{
    memcpy(element, pb->podaci + (size_t)pb->glava * pb->velicinaElementa, pb->velicinaElementa);
    pb->glava = (pb->glava + 1) % pb->kapacitet;
    pb->broj--;
}

int pb_inicijalizuj(ProsirivBafer* pb, int pocetniKapacitet, int maxKapacitet, int velicinaElementa)
{
    if (pocetniKapacitet <= 0 || maxKapacitet < pocetniKapacitet || velicinaElementa <= 0) {
        return 0;
    }
    pb->podaci = (char*)malloc((size_t)pocetniKapacitet * velicinaElementa);
    if (pb->podaci == NULL) {
        printf("[ProsirivBafer] nema memorije\n");
        return 0;
    }
    /* +1 jer pb_probudi pusta jednu propusnicu bez podatka. */
    pb->semPodaci = CreateSemaphore(NULL, 0, maxKapacitet + 1, NULL);
    if (pb->semPodaci == NULL) {
        printf("[ProsirivBafer] CreateSemaphore greska %lu\n", GetLastError());
        free(pb->podaci);
        pb->podaci = NULL;
        return 0;
    }
    InitializeCriticalSection(&pb->cs);
    pb->velicinaElementa = velicinaElementa;
    pb->kapacitet = pocetniKapacitet;
    pb->maxKapacitet = maxKapacitet;
    pb->glava = 0;
    pb->rep = 0;
    pb->broj = 0;
    return 1;
}

void pb_unisti(ProsirivBafer* pb)
{
    if (pb->podaci == NULL) {
        return;
    }
    DeleteCriticalSection(&pb->cs);
    CloseHandle(pb->semPodaci);
    free(pb->podaci);
    pb->podaci = NULL;
}

int pb_upisi(ProsirivBafer* pb, const void* element)
{
    for (;;) {
        int stariKapacitet, noviKapacitet;
        char* novi;
        char* zaOslobadjanje;

        EnterCriticalSection(&pb->cs);
        if (pb->broj < pb->kapacitet) {
            memcpy(pb->podaci + (size_t)pb->rep * pb->velicinaElementa, element, pb->velicinaElementa);
            pb->rep = (pb->rep + 1) % pb->kapacitet;
            pb->broj++;
            LeaveCriticalSection(&pb->cs);
            ReleaseSemaphore(pb->semPodaci, 1, NULL);
            return 1;
        }
        if (pb->kapacitet >= pb->maxKapacitet) {
            LeaveCriticalSection(&pb->cs);
            return 0;
        }
        stariKapacitet = pb->kapacitet;
        LeaveCriticalSection(&pb->cs);

        /* Nov niz se zauzima van kriticne sekcije, da citalac ne ceka na malloc. */
        noviKapacitet = stariKapacitet * 2;
        if (noviKapacitet > pb->maxKapacitet) {
            noviKapacitet = pb->maxKapacitet;
        }
        novi = (char*)malloc((size_t)noviKapacitet * pb->velicinaElementa);
        if (novi == NULL) {
            printf("[ProsirivBafer] nema memorije za rast na %d elemenata\n", noviKapacitet);
            return -1;
        }

        EnterCriticalSection(&pb->cs);
        if (pb->kapacitet == stariKapacitet) {
            prepisi(pb, novi);
            zaOslobadjanje = pb->podaci;
            pb->podaci = novi;
            pb->kapacitet = noviKapacitet;
            pb->glava = 0;
            pb->rep = pb->broj % noviKapacitet;
        } else {
            zaOslobadjanje = novi;  /* drugi upisivac je vec povecao bafer */
        }
        LeaveCriticalSection(&pb->cs);
        free(zaOslobadjanje);
        /* ponovo kroz petlju: sada ima mesta */
    }
}

int pb_cekaj(ProsirivBafer* pb)
{
    if (WaitForSingleObject(pb->semPodaci, INFINITE) != WAIT_OBJECT_0) {
        printf("[ProsirivBafer] WaitForSingleObject greska %lu\n", GetLastError());
        return 0;
    }
    return 1;
}

int pb_uzmiPosleCekanja(ProsirivBafer* pb, void* element)
{
    int uzeto = 0;
    EnterCriticalSection(&pb->cs);
    if (pb->broj > 0) {
        skini(pb, element);
        uzeto = 1;
    }
    LeaveCriticalSection(&pb->cs);
    return uzeto;
}

int pb_pokusajCitanje(ProsirivBafer* pb, void* element)
{
    if (WaitForSingleObject(pb->semPodaci, 0) != WAIT_OBJECT_0) {
        return 0;
    }
    return pb_uzmiPosleCekanja(pb, element);
}

void pb_probudi(ProsirivBafer* pb)
{
    ReleaseSemaphore(pb->semPodaci, 1, NULL);
}

int pb_broj(ProsirivBafer* pb)
{
    int broj;
    EnterCriticalSection(&pb->cs);
    broj = pb->broj;
    LeaveCriticalSection(&pb->cs);
    return broj;
}

int pb_kapacitet(ProsirivBafer* pb)
{
    int kapacitet;
    EnterCriticalSection(&pb->cs);
    kapacitet = pb->kapacitet;
    LeaveCriticalSection(&pb->cs);
    return kapacitet;
}
