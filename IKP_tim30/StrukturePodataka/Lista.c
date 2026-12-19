#include "Lista.h"

#include <stdio.h>
#include <stdlib.h>

void lista_inicijalizuj(Lista* lista)
{
    lista->glava = NULL;
    lista->rep = NULL;
    lista->broj = 0;
}

CvorListe* lista_dodajNaKraj(Lista* lista, void* vrednost)
{
    CvorListe* cvor = (CvorListe*)malloc(sizeof(CvorListe));
    if (cvor == NULL) {
        printf("[Lista] nema memorije\n");
        return NULL;
    }
    cvor->vrednost = vrednost;
    cvor->sledeci = NULL;
    cvor->prethodni = lista->rep;
    if (lista->rep != NULL) {
        lista->rep->sledeci = cvor;
    } else {
        lista->glava = cvor;
    }
    lista->rep = cvor;
    lista->broj++;
    return cvor;
}

void* lista_ukloni(Lista* lista, CvorListe* cvor)
{
    void* vrednost = cvor->vrednost;

    if (cvor->prethodni != NULL) {
        cvor->prethodni->sledeci = cvor->sledeci;
    } else {
        lista->glava = cvor->sledeci;
    }
    if (cvor->sledeci != NULL) {
        cvor->sledeci->prethodni = cvor->prethodni;
    } else {
        lista->rep = cvor->prethodni;
    }
    free(cvor);
    lista->broj--;
    return vrednost;
}

CvorListe* lista_nadji(const Lista* lista, const void* vrednost)
{
    CvorListe* cvor;
    for (cvor = lista->glava; cvor != NULL; cvor = cvor->sledeci) {
        if (cvor->vrednost == vrednost) {
            return cvor;
        }
    }
    return NULL;
}

int lista_broj(const Lista* lista)
{
    return lista->broj;
}

void lista_unisti(Lista* lista, ListaOslobodi oslobodi)
{
    CvorListe* cvor = lista->glava;
    while (cvor != NULL) {
        CvorListe* sledeci = cvor->sledeci;
        if (oslobodi != NULL) {
            oslobodi(cvor->vrednost);
        }
        free(cvor);
        cvor = sledeci;
    }
    lista_inicijalizuj(lista);
}
