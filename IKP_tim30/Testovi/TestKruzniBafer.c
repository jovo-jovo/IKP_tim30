#include "Testovi.h"
#include "KruzniBafer.h"

#include <stdlib.h>

#define BROJ_PO_PROIZVODJACU 20000

typedef struct {
    KruzniBafer* kb;
    int pocetak;   
} ParametriProizvodjaca;

/* Nit proizvodjac: upisuje BROJ_PO_PROIZVODJACU uzastopnih brojeva od zadatog pocetka. */
static DWORD WINAPI proizvodjac(LPVOID parametar)
{
    ParametriProizvodjaca* p = (ParametriProizvodjaca*)parametar;
    int i;
    for (i = 0; i < BROJ_PO_PROIZVODJACU; i++) {
        int vrednost = p->pocetak + i;
        kb_upisi(p->kb, &vrednost, NULL);
    }
    free(p);
    return 0;
}

void test_kruzniBafer(void)
{
    KruzniBafer kb;
    int x, i;
    HANDLE kraj;

    printf("KruzniBafer: osnovne operacije\n");

    PROVERI(kb_inicijalizuj(&kb, 3, sizeof(int)) == 1);
    PROVERI(kb_broj(&kb) == 0);
    PROVERI(kb_pokusajCitanje(&kb, &x) == 0);          

    for (i = 1; i <= 3; i++) {
        PROVERI(kb_pokusajUpis(&kb, &i) == 1);
    }
    i = 4;
    PROVERI(kb_pokusajUpis(&kb, &i) == 0);            
    PROVERI(kb_broj(&kb) == 3);

    PROVERI(kb_pokusajCitanje(&kb, &x) == 1 && x == 1); 
    PROVERI(kb_pokusajCitanje(&kb, &x) == 1 && x == 2);

    i = 4;
    PROVERI(kb_pokusajUpis(&kb, &i) == 1);
    i = 5;
    PROVERI(kb_pokusajUpis(&kb, &i) == 1);
    PROVERI(kb_pokusajUpis(&kb, &i) == 0);
    PROVERI(kb_pokusajCitanje(&kb, &x) == 1 && x == 3);
    PROVERI(kb_pokusajCitanje(&kb, &x) == 1 && x == 4);
    PROVERI(kb_pokusajCitanje(&kb, &x) == 1 && x == 5);
    PROVERI(kb_pokusajCitanje(&kb, &x) == 0);
    PROVERI(kb_broj(&kb) == 0);

    kraj = CreateEvent(NULL, TRUE, FALSE, NULL);
    PROVERI(kraj != NULL);
    SetEvent(kraj);
    PROVERI(kb_citaj(&kb, &x, kraj) == 0);
    for (i = 0; i < 3; i++) {
        kb_pokusajUpis(&kb, &i);
    }
    PROVERI(kb_upisi(&kb, &i, kraj) == 0);
    ResetEvent(kraj);
    PROVERI(kb_citaj(&kb, &x, kraj) == 1 && x == 0);
    PROVERI(kb_upisi(&kb, &i, kraj) == 1);
    CloseHandle(kraj);

    kb_unisti(&kb);
}

void test_kruzniBaferNiti(void)
{
    KruzniBafer kb;
    HANDLE niti[2];
    int i, x;
    int poslednji[2] = { -1, -1 };
    int redosledDobar = 1;
    long long zbir = 0, ocekivaniZbir = 0;

    printf("KruzniBafer: dva proizvodjaca i jedan potrosac\n");

    PROVERI(kb_inicijalizuj(&kb, 16, sizeof(int)) == 1);

    for (i = 0; i < 2; i++) {
        ParametriProizvodjaca* p = (ParametriProizvodjaca*)malloc(sizeof(ParametriProizvodjaca));
        if (p == NULL) {
            PROVERI(p != NULL);
            return;
        }
        p->kb = &kb;
        p->pocetak = i * 1000000;
        niti[i] = CreateThread(NULL, 0, proizvodjac, p, 0, NULL);
        PROVERI(niti[i] != NULL);
    }

    for (i = 0; i < 2 * BROJ_PO_PROIZVODJACU; i++) {
        int koji;
        kb_citaj(&kb, &x, NULL);
        koji = x / 1000000;
        if (x <= poslednji[koji]) {
            redosledDobar = 0;
        }
        poslednji[koji] = x;
        zbir += x;
    }
    for (i = 0; i < BROJ_PO_PROIZVODJACU; i++) {
        ocekivaniZbir += i + (1000000 + i);
    }

    WaitForMultipleObjects(2, niti, TRUE, INFINITE);
    CloseHandle(niti[0]);
    CloseHandle(niti[1]);

    PROVERI(redosledDobar);
    PROVERI(zbir == ocekivaniZbir);
    PROVERI(kb_broj(&kb) == 0);
    kb_unisti(&kb);
}
