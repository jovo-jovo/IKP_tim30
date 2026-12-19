#include "Testovi.h"
#include "HashMapa.h"

#include <stdlib.h>

#define BROJ_ELEMENATA 5000

static int g_brojOslobodjenih = 0;

/* Oslobadja vrednost i broji pozive (provera da hm_unisti oslobodi sve). */
static void oslobodiIBroji(void* vrednost)
{
    free(vrednost);
    g_brojOslobodjenih++;
}

/* Posetilac: sabira kljuceve cija je vrednost tacno dvostruki kljuc. */
static void saberi(int kljuc, void* vrednost, void* kontekst)
{
    long long* zbir = (long long*)kontekst;
    if (*(int*)vrednost == kljuc * 2) {
        *zbir += kljuc;
    }
}

void test_hashMapa(void)
{
    HashMapa mapa;
    int i;
    int sviNadjeni = 1, obrisaniNestali = 1, ostaliTu = 1;
    long long zbir = 0, ocekivaniZbir = 0;
    int a = 1, b = 2, c = 3;

    printf("HashMapa: mnogo elemenata\n");

    PROVERI(hm_inicijalizuj(&mapa, 1024) == 1);
    PROVERI(hm_broj(&mapa) == 0);
    PROVERI(hm_nadji(&mapa, 5) == NULL);
    PROVERI(hm_obrisi(&mapa, 5) == NULL);

    for (i = 0; i < BROJ_ELEMENATA; i++) {
        int* v = (int*)malloc(sizeof(int));
        if (v == NULL) {
            PROVERI(v != NULL);
            return;
        }
        *v = (i - BROJ_ELEMENATA / 2) * 2;
        PROVERI(hm_ubaci(&mapa, i - BROJ_ELEMENATA / 2, v) == 1);
    }
    PROVERI(hm_broj(&mapa) == BROJ_ELEMENATA);

    PROVERI(hm_ubaci(&mapa, 0, &a) == 0);
    PROVERI(hm_broj(&mapa) == BROJ_ELEMENATA);
    PROVERI(hm_ubaci(&mapa, 999999, NULL) == -1);

    for (i = 0; i < BROJ_ELEMENATA; i++) {
        int kljuc = i - BROJ_ELEMENATA / 2;
        int* v = (int*)hm_nadji(&mapa, kljuc);
        if (v == NULL || *v != kljuc * 2) {
            sviNadjeni = 0;
        }
    }
    PROVERI(sviNadjeni);

    hm_zaSvaki(&mapa, saberi, &zbir);
    for (i = 0; i < BROJ_ELEMENATA; i++) {
        ocekivaniZbir += i - BROJ_ELEMENATA / 2;
    }
    PROVERI(zbir == ocekivaniZbir);

    for (i = 0; i < BROJ_ELEMENATA; i += 2) {
        int* v = (int*)hm_obrisi(&mapa, i - BROJ_ELEMENATA / 2);
        if (v == NULL) {
            obrisaniNestali = 0;
        }
        free(v);
    }
    for (i = 0; i < BROJ_ELEMENATA; i++) {
        void* v = hm_nadji(&mapa, i - BROJ_ELEMENATA / 2);
        if (i % 2 == 0 && v != NULL) obrisaniNestali = 0;
        if (i % 2 == 1 && v == NULL) ostaliTu = 0;
    }
    PROVERI(obrisaniNestali);
    PROVERI(ostaliTu);
    PROVERI(hm_broj(&mapa) == BROJ_ELEMENATA / 2);

    g_brojOslobodjenih = 0;
    hm_unisti(&mapa, oslobodiIBroji);
    PROVERI(g_brojOslobodjenih == BROJ_ELEMENATA / 2);

    printf("HashMapa: kolizije (jedna korpa)\n");

    PROVERI(hm_inicijalizuj(&mapa, 1) == 1);
    PROVERI(hm_ubaci(&mapa, 10, &a) == 1);
    PROVERI(hm_ubaci(&mapa, 20, &b) == 1);
    PROVERI(hm_ubaci(&mapa, 30, &c) == 1);
    PROVERI(hm_nadji(&mapa, 10) == &a && hm_nadji(&mapa, 20) == &b && hm_nadji(&mapa, 30) == &c);

    PROVERI(hm_obrisi(&mapa, 20) == &b);        
    PROVERI(hm_nadji(&mapa, 10) == &a && hm_nadji(&mapa, 30) == &c && hm_nadji(&mapa, 20) == NULL);
    PROVERI(hm_obrisi(&mapa, 30) == &c);        
    PROVERI(hm_nadji(&mapa, 10) == &a);
    PROVERI(hm_ubaci(&mapa, 40, &b) == 1);
    PROVERI(hm_obrisi(&mapa, 10) == &a);       
    PROVERI(hm_nadji(&mapa, 40) == &b && hm_broj(&mapa) == 1);
    PROVERI(hm_obrisi(&mapa, 10) == NULL);      

    hm_unisti(&mapa, NULL);                     
    PROVERI(mapa.korpe == NULL);
}
