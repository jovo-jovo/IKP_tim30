#include "Mreza.h"
#include "Protokol.h"
#include "Poruke.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RTU         60
#define MAX_DUZINA_REDA 256

typedef struct {
    int32_t point;
    double donja, gornja, histerezis;
} TackaRtu;

typedef struct {
    int             id;
    int             brojRtu;
    double          merenjaUSekundi;
    int             trajanjeS;
    int             procenatVan;
    const TackaRtu* tacke;
    int             brojTacaka;
    const char*     adresa;
    volatile LONG*  ukupnoPoslato;
} ParametriRtu;

/* Pseudoslucajan broj (xorshift32); svaka nit ima svoje stanje, pa nije potrebna sinhronizacija. */
static uint32_t slucajan(uint32_t* stanje)
{
    uint32_t x = *stanje;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *stanje = x;
    return x;
}

/* Pseudoslucajan broj u opsegu [0, 1). */
static double slucajan01(uint32_t* stanje)
{
    return (slucajan(stanje) >> 8) / 16777216.0;
}

/* Ucitava tacke iz istog fajla koji koristi server, da bi RTU znao granice. Vraca niz (free) ili NULL. */
static TackaRtu* ucitajTacke(const char* putanja, int* broj)
{
    FILE* fajl = NULL;
    char red[MAX_DUZINA_REDA];
    TackaRtu* tacke = NULL;
    int kapacitet = 0;

    *broj = 0;
    if (fopen_s(&fajl, putanja, "r") != 0 || fajl == NULL) {
        printf("[RTU] ne mogu da otvorim %s\n", putanja);
        return NULL;
    }
    while (fgets(red, sizeof(red), fajl) != NULL) {
        TackaRtu t;
        if (sscanf_s(red, "%d %lf %lf %lf", &t.point, &t.donja, &t.gornja, &t.histerezis) != 4) {
            continue;
        }
        if (*broj == kapacitet) {
            int noviKapacitet = kapacitet == 0 ? 64 : kapacitet * 2;
            TackaRtu* novi = (TackaRtu*)realloc(tacke, (size_t)noviKapacitet * sizeof(TackaRtu));
            if (novi == NULL) {
                free(tacke);
                fclose(fajl);
                return NULL;
            }
            tacke = novi;
            kapacitet = noviKapacitet;
        }
        tacke[(*broj)++] = t;
    }
    fclose(fajl);
    if (*broj == 0) {
        printf("[RTU] %s nema tacaka\n", putanja);
        free(tacke);
        return NULL;
    }
    return tacke;
}

/* Pravi vrednost merenja: sa verovatnocom procenatVan van granica, inace sigurno u granicama uz histerezis. */
static double napraviVrednost(const TackaRtu* t, int procenatVan, uint32_t* stanje)
{
    double opseg = t->gornja - t->donja;
    if ((int)(slucajan(stanje) % 100) < procenatVan) {
        double odstupanje = 1.0 + slucajan01(stanje) * opseg * 0.2;
        return (slucajan(stanje) & 1) ? t->gornja + odstupanje : t->donja - odstupanje;
    } else {
        double dole = t->donja + t->histerezis;
        double gore = t->gornja - t->histerezis;
        return dole + (gore - dole) * (0.01 + 0.98 * slucajan01(stanje));
    }
}

/* Nit jednog RTU-a: svoja TCP veza i ravnomerno slanje merenja (SendMeasurement) do isteka trajanja. */
static DWORD WINAPI nitRtu(LPVOID parametar)
{
    ParametriRtu* p = (ParametriRtu*)parametar;
    LARGE_INTEGER frekvencija, pocetak, sada;
    uint32_t stanje = 2463534242u ^ (uint32_t)(p->id * 2654435761u) ^ GetTickCount();
    LONG poslato = 0;
    char podaci[MERENJE_VELICINA];
    int indeks = p->id % p->brojTacaka;
    SOCKET s;

    if (stanje == 0) {
        stanje = 1;
    }

    s = mreza_poveziSe(p->adresa, PORT_RTU);
    if (s == INVALID_SOCKET) {
        printf("[RTU %d] nije povezan na server\n", p->id);
        free(p);
        return 1;
    }

    QueryPerformanceFrequency(&frekvencija);
    QueryPerformanceCounter(&pocetak);

    for (;;) {
        double proteklo;
        LONG cilj;

        QueryPerformanceCounter(&sada);
        proteklo = (double)(sada.QuadPart - pocetak.QuadPart) / (double)frekvencija.QuadPart;
        if (proteklo >= p->trajanjeS) {
            break;
        }

        cilj = (LONG)(proteklo * p->merenjaUSekundi) + 1;
        while (poslato < cilj) {
            Merenje m;
            const TackaRtu* t = &p->tacke[indeks];

            indeks += p->brojRtu;
            if (indeks >= p->brojTacaka) {
                indeks = p->id % p->brojTacaka;
            }

            m.point = t->point;
            m.vrednost = napraviVrednost(t, p->procenatVan, &stanje);
            QueryPerformanceCounter(&sada);
            m.vremeMerenja = sada.QuadPart;
            poruke_upisiMerenje(podaci, &m);

            if (mreza_posaljiPoruku(s, PORUKA_MERENJE, podaci, MERENJE_VELICINA) != 1) {
                printf("[RTU %d] veza sa serverom je prekinuta\n", p->id);
                goto kraj;
            }
            poslato++;
        }
        Sleep(1);
    }

kraj:
    mreza_zatvori(&s);
    InterlockedExchangeAdd(p->ukupnoPoslato, poslato);
    free(p);
    return 0;
}

/* RtuSimulator.exe [brojRtu] [merenjaUSekundi ukupno] [trajanjeS] [procenatVan] [tacke.txt] [adresa] */
int main(int argc, char* argv[])
{
    int brojRtu = (argc > 1) ? atoi(argv[1]) : 1;
    double merenjaUSekundi = (argc > 2) ? atof(argv[2]) : 10.0;
    int trajanjeS = (argc > 3) ? atoi(argv[3]) : 10;
    int procenatVan = (argc > 4) ? atoi(argv[4]) : 20;
    const char* putanjaTacaka = (argc > 5) ? argv[5] : "..\\Server\\tacke.txt";
    const char* adresa = (argc > 6) ? argv[6] : "127.0.0.1";
    HANDLE niti[MAX_RTU];
    int brojNiti = 0;
    TackaRtu* tacke;
    int brojTacaka;
    volatile LONG ukupnoPoslato = 0;
    LARGE_INTEGER frekvencija, pocetak, kraj;
    double trajalo;
    int i;

    if (brojRtu < 1 || brojRtu > MAX_RTU || merenjaUSekundi <= 0 || trajanjeS < 1 ||
        procenatVan < 0 || procenatVan > 100) {
        printf("Upotreba: RtuSimulator.exe [brojRtu 1-%d] [merenjaUSekundi] [trajanjeS] "
               "[procenatVan 0-100] [tacke.txt] [adresa]\n", MAX_RTU);
        return 1;
    }

    tacke = ucitajTacke(putanjaTacaka, &brojTacaka);
    if (tacke == NULL) {
        return 1;
    }
    if (!mreza_inicijalizuj()) {
        free(tacke);
        return 1;
    }

    printf("[RTU] %d RTU-ova, ukupno %.0f merenja/s, %d s, %d%% van granica, %d tacaka\n",
           brojRtu, merenjaUSekundi, trajanjeS, procenatVan, brojTacaka);

    QueryPerformanceFrequency(&frekvencija);
    QueryPerformanceCounter(&pocetak);

    for (i = 0; i < brojRtu; i++) {
        ParametriRtu* p = (ParametriRtu*)malloc(sizeof(ParametriRtu));
        if (p == NULL) {
            printf("[RTU] nema memorije\n");
            break;
        }
        p->id = i;
        p->brojRtu = brojRtu;
        p->merenjaUSekundi = merenjaUSekundi / brojRtu;
        p->trajanjeS = trajanjeS;
        p->procenatVan = procenatVan;
        p->tacke = tacke;
        p->brojTacaka = brojTacaka;
        p->adresa = adresa;
        p->ukupnoPoslato = &ukupnoPoslato;

        niti[brojNiti] = CreateThread(NULL, 0, nitRtu, p, 0, NULL);
        if (niti[brojNiti] == NULL) {
            printf("[RTU] CreateThread greska %lu\n", GetLastError());
            free(p);
            break;
        }
        brojNiti++;
    }

    if (brojNiti > 0) {
        WaitForMultipleObjects((DWORD)brojNiti, niti, TRUE, INFINITE);
    }
    for (i = 0; i < brojNiti; i++) {
        CloseHandle(niti[i]);
    }

    QueryPerformanceCounter(&kraj);
    trajalo = (double)(kraj.QuadPart - pocetak.QuadPart) / (double)frekvencija.QuadPart;
    printf("[RTU] poslato %ld merenja za %.1f s (%.0f merenja/s)\n",
           ukupnoPoslato, trajalo, ukupnoPoslato / trajalo);

    mreza_zavrsi();
    free(tacke);
    return 0;
}
