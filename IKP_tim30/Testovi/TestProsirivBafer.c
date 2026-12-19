#include "Testovi.h"
#include "ProsirivBafer.h"

#define BROJ_U_NITI 50000

typedef struct {
    ProsirivBafer* pb;
    volatile LONG  kraj;
    int            procitano;
    int            redosledDobar;
} ParametriCitaoca;

/* Citalac kao nit TS: ceka podatke, posle budjenja proveri zastavicu, pa cita. */
static DWORD WINAPI citalac(LPVOID parametar)
{
    ParametriCitaoca* p = (ParametriCitaoca*)parametar;
    int x;
    for (;;) {
        if (!pb_cekaj(p->pb)) {
            break;
        }
        if (InterlockedCompareExchange(&p->kraj, 0, 0) != 0 && pb_broj(p->pb) == 0) {
            break;
        }
        if (pb_uzmiPosleCekanja(p->pb, &x)) {
            if (x != p->procitano) {
                p->redosledDobar = 0;
            }
            p->procitano++;
        }
    }
    return 0;
}

void test_prosirivBafer(void)
{
    ProsirivBafer pb;
    int x, i, sveDobro;

    printf("ProsirivBafer: osnovne operacije i rast\n");

    PROVERI(pb_inicijalizuj(&pb, 0, 10, sizeof(int)) == 0);
    PROVERI(pb_inicijalizuj(&pb, 4, 2, sizeof(int)) == 0);
    PROVERI(pb_inicijalizuj(&pb, 2, 10, sizeof(int)) == 1);
    PROVERI(pb_broj(&pb) == 0 && pb_kapacitet(&pb) == 2);
    PROVERI(pb_pokusajCitanje(&pb, &x) == 0);

    /* glava se pomeri, pa rast mora da prepise elemente koji su presli preko kraja niza */
    i = 100; PROVERI(pb_upisi(&pb, &i) == 1);
    i = 101; PROVERI(pb_upisi(&pb, &i) == 1);
    PROVERI(pb_pokusajCitanje(&pb, &x) == 1 && x == 100);
    i = 0; PROVERI(pb_upisi(&pb, &i) == 1);        /* rep presao na pocetak */
    PROVERI(pb_kapacitet(&pb) == 2);
    for (i = 1; i < 9; i++) {
        PROVERI(pb_upisi(&pb, &i) == 1);
    }
    PROVERI(pb_kapacitet(&pb) == 10);              /* 2 -> 4 -> 8 -> 10 (granica) */
    PROVERI(pb_broj(&pb) == 10);
    i = 99;
    PROVERI(pb_upisi(&pb, &i) == 0);               /* pun na najvecem kapacitetu */
    PROVERI(pb_broj(&pb) == 10);

    PROVERI(pb_pokusajCitanje(&pb, &x) == 1 && x == 101);
    sveDobro = 1;
    for (i = 0; i < 9; i++) {
        if (pb_pokusajCitanje(&pb, &x) != 1 || x != i) {
            sveDobro = 0;
        }
    }
    PROVERI(sveDobro);
    PROVERI(pb_pokusajCitanje(&pb, &x) == 0 && pb_broj(&pb) == 0);

    /* budjenje bez podatka */
    pb_probudi(&pb);
    PROVERI(pb_cekaj(&pb) == 1);
    PROVERI(pb_uzmiPosleCekanja(&pb, &x) == 0);
    pb_unisti(&pb);
    PROVERI(pb.podaci == NULL);
}

void test_prosirivBaferNiti(void)
{
    ProsirivBafer pb;
    ParametriCitaoca p;
    HANDLE nit;
    int i, sviUpisani = 1;

    printf("ProsirivBafer: upisivac i citalac u posebnim nitima\n");

    PROVERI(pb_inicijalizuj(&pb, 4, BROJ_U_NITI, sizeof(int)) == 1);
    p.pb = &pb;
    p.kraj = 0;
    p.procitano = 0;
    p.redosledDobar = 1;
    nit = CreateThread(NULL, 0, citalac, &p, 0, NULL);
    PROVERI(nit != NULL);
    if (nit == NULL) {
        pb_unisti(&pb);
        return;
    }

    for (i = 0; i < BROJ_U_NITI; i++) {
        if (pb_upisi(&pb, &i) != 1) {
            sviUpisani = 0;
        }
    }
    InterlockedExchange(&p.kraj, 1);
    pb_probudi(&pb);
    WaitForSingleObject(nit, INFINITE);
    CloseHandle(nit);

    PROVERI(sviUpisani);
    PROVERI(p.procitano == BROJ_U_NITI);
    PROVERI(p.redosledDobar);
    PROVERI(pb_broj(&pb) == 0);
    pb_unisti(&pb);
}
