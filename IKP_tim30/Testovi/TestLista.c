#include "Testovi.h"
#include "Lista.h"

#include <stdlib.h>

#define BROJ_ELEMENATA 10000

static int g_brojOslobodjenih = 0;

/* Oslobadja vrednost i broji pozive (provera da lista_unisti oslobodi sve). */
static void oslobodiIBroji(void* vrednost)
{
    free(vrednost);
    g_brojOslobodjenih++;
}

/* Proverava da li lista, citana napred i nazad, sadrzi tacno ocekivane vrednosti. */
static int sadrzi(const Lista* lista, void* const* ocekivano, int broj)
{
    CvorListe* cvor;
    int i = 0;

    if (lista_broj(lista) != broj) {
        return 0;
    }
    for (cvor = lista->glava; cvor != NULL; cvor = cvor->sledeci, i++) {
        if (i >= broj || cvor->vrednost != ocekivano[i]) {
            return 0;
        }
    }
    if (i != broj) {
        return 0;
    }
    for (cvor = lista->rep; cvor != NULL; cvor = cvor->prethodni) {
        i--;
        if (i < 0 || cvor->vrednost != ocekivano[i]) {
            return 0;
        }
    }
    return i == 0;
}

void test_lista(void)
{
    Lista lista;
    int a = 1, b = 2, c = 3, d = 4;
    CvorListe *ca, *cb, *cc, *cd;
    CvorListe** cvorovi;
    int i, redosledDobar = 1;

    printf("Lista: osnovne operacije\n");

    lista_inicijalizuj(&lista);
    PROVERI(lista_broj(&lista) == 0 && lista.glava == NULL && lista.rep == NULL);
    PROVERI(lista_nadji(&lista, &a) == NULL);

    ca = lista_dodajNaKraj(&lista, &a);
    cb = lista_dodajNaKraj(&lista, &b);
    cc = lista_dodajNaKraj(&lista, &c);
    cd = lista_dodajNaKraj(&lista, &d);
    PROVERI(ca != NULL && cb != NULL && cc != NULL && cd != NULL);
    {
        void* ocekivano[] = { &a, &b, &c, &d };
        PROVERI(sadrzi(&lista, ocekivano, 4));
    }
    PROVERI(lista_nadji(&lista, &c) == cc);

    PROVERI(lista_ukloni(&lista, cb) == &b);        /* iz sredine */
    {
        void* ocekivano[] = { &a, &c, &d };
        PROVERI(sadrzi(&lista, ocekivano, 3));
    }
    PROVERI(lista_ukloni(&lista, ca) == &a);        /* glava */
    {
        void* ocekivano[] = { &c, &d };
        PROVERI(sadrzi(&lista, ocekivano, 2));
    }
    PROVERI(lista_ukloni(&lista, cd) == &d);        /* rep */
    {
        void* ocekivano[] = { &c };
        PROVERI(sadrzi(&lista, ocekivano, 1));
    }
    PROVERI(lista_nadji(&lista, &d) == NULL);
    PROVERI(lista_ukloni(&lista, cc) == &c);        /* jedini element */
    PROVERI(lista_broj(&lista) == 0 && lista.glava == NULL && lista.rep == NULL);

    cb = lista_dodajNaKraj(&lista, &b);             /* lista radi i posle praznjenja */
    {
        void* ocekivano[] = { &b };
        PROVERI(cb != NULL && sadrzi(&lista, ocekivano, 1));
    }
    lista_unisti(&lista, NULL);
    PROVERI(lista_broj(&lista) == 0 && lista.glava == NULL);

    printf("Lista: mnogo elemenata\n");

    cvorovi = (CvorListe**)malloc(BROJ_ELEMENATA * sizeof(CvorListe*));
    if (cvorovi == NULL) {
        PROVERI(cvorovi != NULL);
        return;
    }
    for (i = 0; i < BROJ_ELEMENATA; i++) {
        int* v = (int*)malloc(sizeof(int));
        if (v == NULL) {
            PROVERI(v != NULL);
            break;
        }
        *v = i;
        cvorovi[i] = lista_dodajNaKraj(&lista, v);
    }
    PROVERI(lista_broj(&lista) == BROJ_ELEMENATA);

    for (i = 0; i < BROJ_ELEMENATA; i += 2) {       /* ukloni svaki drugi */
        free(lista_ukloni(&lista, cvorovi[i]));
    }
    PROVERI(lista_broj(&lista) == BROJ_ELEMENATA / 2);
    {
        CvorListe* cvor;
        int ocekivano = 1;
        for (cvor = lista.glava; cvor != NULL; cvor = cvor->sledeci) {
            if (*(int*)cvor->vrednost != ocekivano) {
                redosledDobar = 0;
            }
            ocekivano += 2;
        }
    }
    PROVERI(redosledDobar);

    g_brojOslobodjenih = 0;
    lista_unisti(&lista, oslobodiIBroji);
    PROVERI(g_brojOslobodjenih == BROJ_ELEMENATA / 2);
    PROVERI(lista_broj(&lista) == 0 && lista.rep == NULL);
    free(cvorovi);
}
