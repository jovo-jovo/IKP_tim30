#ifndef KRUZNI_BAFER_H
#define KRUZNI_BAFER_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

typedef struct {
    char* podaci;           
    int velicinaElementa;
    int kapacitet;
    int glava;              
    int rep;                 
    int broj;           
    CRITICAL_SECTION cs;
    HANDLE semPodaci;       
    HANDLE semMesta;         
} KruzniBafer;

int kb_inicijalizuj(KruzniBafer* kb, int kapacitet, int velicinaElementa);

void kb_unisti(KruzniBafer* kb);

int kb_upisi(KruzniBafer* kb, const void* element, HANDLE kraj);

int kb_pokusajUpis(KruzniBafer* kb, const void* element);

int kb_citaj(KruzniBafer* kb, void* element, HANDLE kraj);

int kb_pokusajCitanje(KruzniBafer* kb, void* element);

void kb_uzmiPosleCekanja(KruzniBafer* kb, void* element);

int kb_broj(KruzniBafer* kb);

#endif
