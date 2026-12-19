#include "HashMapa.h"

#include <stdio.h>
#include <stdlib.h>

/* Indeks korpe za kljuc (multiplikativni hash). */
static int indeksKorpe(const HashMapa* mapa, int kljuc)
{
    unsigned int h = (unsigned int)kljuc * 2654435761u;
    return (int)(h % (unsigned int)mapa->brojKorpi);
}

int hm_inicijalizuj(HashMapa* mapa, int brojKorpi)
{
    if (brojKorpi <= 0) {
        return 0;
    }
    mapa->korpe = (CvorHashMape**)calloc((size_t)brojKorpi, sizeof(CvorHashMape*));
    if (mapa->korpe == NULL) {
        printf("[HashMapa] nema memorije\n");
        return 0;
    }
    mapa->brojKorpi = brojKorpi;
    mapa->brojElemenata = 0;
    return 1;
}

void hm_unisti(HashMapa* mapa, HashMapaOslobodi oslobodi)
{
    int i;
    if (mapa->korpe == NULL) {
        return;
    }
    for (i = 0; i < mapa->brojKorpi; i++) {
        CvorHashMape* cvor = mapa->korpe[i];
        while (cvor != NULL) {
            CvorHashMape* sledeci = cvor->sledeci;
            if (oslobodi != NULL) {
                oslobodi(cvor->vrednost);
            }
            free(cvor);
            cvor = sledeci;
        }
    }
    free(mapa->korpe);
    mapa->korpe = NULL;
    mapa->brojKorpi = 0;
    mapa->brojElemenata = 0;
}

int hm_ubaci(HashMapa* mapa, int kljuc, void* vrednost)
{
    int i;
    CvorHashMape* cvor;

    if (vrednost == NULL) {
        return -1;
    }
    i = indeksKorpe(mapa, kljuc);
    for (cvor = mapa->korpe[i]; cvor != NULL; cvor = cvor->sledeci) {
        if (cvor->kljuc == kljuc) {
            return 0;
        }
    }

    cvor = (CvorHashMape*)malloc(sizeof(CvorHashMape));
    if (cvor == NULL) {
        printf("[HashMapa] nema memorije\n");
        return -1;
    }
    cvor->kljuc = kljuc;
    cvor->vrednost = vrednost;
    cvor->sledeci = mapa->korpe[i];  
    mapa->korpe[i] = cvor;
    mapa->brojElemenata++;
    return 1;
}

void* hm_nadji(const HashMapa* mapa, int kljuc)
{
    CvorHashMape* cvor;
    for (cvor = mapa->korpe[indeksKorpe(mapa, kljuc)]; cvor != NULL; cvor = cvor->sledeci) {
        if (cvor->kljuc == kljuc) {
            return cvor->vrednost;
        }
    }
    return NULL;
}

void* hm_obrisi(HashMapa* mapa, int kljuc)
{
    int i = indeksKorpe(mapa, kljuc);
    CvorHashMape* prethodni = NULL;
    CvorHashMape* cvor = mapa->korpe[i];

    while (cvor != NULL) {
        if (cvor->kljuc == kljuc) {
            void* vrednost = cvor->vrednost;
            if (prethodni == NULL) {
                mapa->korpe[i] = cvor->sledeci;
            } else {
                prethodni->sledeci = cvor->sledeci;
            }
            free(cvor);
            mapa->brojElemenata--;
            return vrednost;
        }
        prethodni = cvor;
        cvor = cvor->sledeci;
    }
    return NULL;
}

int hm_broj(const HashMapa* mapa)
{
    return mapa->brojElemenata;
}

void hm_zaSvaki(const HashMapa* mapa, HashMapaPosetilac posetilac, void* kontekst)
{
    int i;
    for (i = 0; i < mapa->brojKorpi; i++) {
        CvorHashMape* cvor;
        for (cvor = mapa->korpe[i]; cvor != NULL; cvor = cvor->sledeci) {
            posetilac(cvor->kljuc, cvor->vrednost, kontekst);
        }
    }
}
