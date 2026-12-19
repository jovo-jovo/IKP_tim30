#include "KruzniBafer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ceka na semafor ili dogadjaj za kraj. Vraca 1 ako je dobijen semafor, 0 ako je kraj. */
static int cekaj(HANDLE semafor, HANDLE kraj)
{
    DWORD rezultat;
    if (kraj == NULL) {
        return WaitForSingleObject(semafor, INFINITE) == WAIT_OBJECT_0;
    }
    {
        HANDLE objekti[2];
        objekti[0] = kraj;
        objekti[1] = semafor;
        rezultat = WaitForMultipleObjects(2, objekti, FALSE, INFINITE);
    }
    return rezultat == WAIT_OBJECT_0 + 1;
}

/* Upisuje element na kraj (posle dobijenog slobodnog mesta) i javlja da ima podataka. */
static void stavi(KruzniBafer* kb, const void* element)
{
    EnterCriticalSection(&kb->cs);
    memcpy(kb->podaci + (size_t)kb->rep * kb->velicinaElementa, element, kb->velicinaElementa);
    kb->rep = (kb->rep + 1) % kb->kapacitet;
    kb->broj++;
    LeaveCriticalSection(&kb->cs);
    ReleaseSemaphore(kb->semPodaci, 1, NULL);
}

int kb_inicijalizuj(KruzniBafer* kb, int kapacitet, int velicinaElementa)
{
    if (kapacitet <= 0 || velicinaElementa <= 0) {
        return 0;
    }
    kb->podaci = (char*)malloc((size_t)kapacitet * velicinaElementa);
    if (kb->podaci == NULL) {
        printf("[KruzniBafer] nema memorije\n");
        return 0;
    }
    kb->semPodaci = CreateSemaphore(NULL, 0, kapacitet, NULL);
    kb->semMesta = CreateSemaphore(NULL, kapacitet, kapacitet, NULL);
    if (kb->semPodaci == NULL || kb->semMesta == NULL) {
        printf("[KruzniBafer] CreateSemaphore greska %lu\n", GetLastError());
        if (kb->semPodaci != NULL) CloseHandle(kb->semPodaci);
        if (kb->semMesta != NULL) CloseHandle(kb->semMesta);
        free(kb->podaci);
        kb->podaci = NULL;
        return 0;
    }
    InitializeCriticalSection(&kb->cs);
    kb->velicinaElementa = velicinaElementa;
    kb->kapacitet = kapacitet;
    kb->glava = 0;
    kb->rep = 0;
    kb->broj = 0;
    return 1;
}

void kb_unisti(KruzniBafer* kb)
{
    if (kb->podaci == NULL) {
        return;
    }
    DeleteCriticalSection(&kb->cs);
    CloseHandle(kb->semPodaci);
    CloseHandle(kb->semMesta);
    free(kb->podaci);
    kb->podaci = NULL;
}

int kb_upisi(KruzniBafer* kb, const void* element, HANDLE kraj)
{
    if (!cekaj(kb->semMesta, kraj)) {
        return 0;
    }
    stavi(kb, element);
    return 1;
}

int kb_pokusajUpis(KruzniBafer* kb, const void* element)
{
    if (WaitForSingleObject(kb->semMesta, 0) != WAIT_OBJECT_0) {
        return 0;
    }
    stavi(kb, element);
    return 1;
}

void kb_uzmiPosleCekanja(KruzniBafer* kb, void* element)
{
    EnterCriticalSection(&kb->cs);
    memcpy(element, kb->podaci + (size_t)kb->glava * kb->velicinaElementa, kb->velicinaElementa);
    kb->glava = (kb->glava + 1) % kb->kapacitet;
    kb->broj--;
    LeaveCriticalSection(&kb->cs);
    ReleaseSemaphore(kb->semMesta, 1, NULL);
}

int kb_citaj(KruzniBafer* kb, void* element, HANDLE kraj)
{
    if (!cekaj(kb->semPodaci, kraj)) {
        return 0;
    }
    kb_uzmiPosleCekanja(kb, element);
    return 1;
}

int kb_pokusajCitanje(KruzniBafer* kb, void* element)
{
    if (WaitForSingleObject(kb->semPodaci, 0) != WAIT_OBJECT_0) {
        return 0;
    }
    kb_uzmiPosleCekanja(kb, element);
    return 1;
}

int kb_broj(KruzniBafer* kb)
{
    int broj;
    EnterCriticalSection(&kb->cs);
    broj = kb->broj;
    LeaveCriticalSection(&kb->cs);
    return broj;
}
