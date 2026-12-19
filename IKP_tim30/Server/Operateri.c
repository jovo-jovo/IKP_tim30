#include "Operateri.h"
#include "Poruke.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Najvise bajtova koje TS skupi iz vise malih poruka u jedan send. */
#define PAKET_TS                16384

/* Najduze sto TS ceka na send; posle toga nit zavrsava, pa TOZ nikad ne ceka zauvek na sporog operatera. */
#define SEND_TIMEOUT_MS         2000

static Lista g_operateri;                 /* lista povezanih operatera; menja je samo TOZ */
static volatile LONG g_brojPovezanih = 0; /* kopija broja za ispis iz glavne niti */

/* Salje sve skupljene bajtove. Vraca 1 ako je uspelo. */
static int posaljiPaket(Operater* op, const char* paket, int* popunjeno)
{
    int rezultat = 1;
    if (*popunjeno > 0) {
        rezultat = mreza_posaljiSve(op->socket, paket, *popunjeno) == 1;
        *popunjeno = 0;
    }
    return rezultat;
}

/* Nit TS: cita izlazni bafer svog operatera i salje poruke. Uzastopne male poruke salje jednim send-om. */
static DWORD WINAPI nitTS(LPVOID parametar)
{
    Operater* op = (Operater*)parametar;
    char* paket = (char*)malloc(PAKET_TS);
    int vezaRadi = 1;

    if (paket == NULL) {
        printf("[TS %d] nema memorije\n", op->id);
        return 1;
    }

    while (vezaRadi && InterlockedCompareExchange(&op->kraj, 0, 0) == 0) {
        PorukaOperateru poruka;
        int popunjeno = 0;
        int ima;

        if (!pb_cekaj(&op->izlazni)) {
            break;
        }
        if (InterlockedCompareExchange(&op->kraj, 0, 0) != 0) {
            break;
        }
        ima = pb_uzmiPosleCekanja(&op->izlazni, &poruka);
        while (ima && vezaRadi) {
            if (poruka.dinamicka != NULL) {
                vezaRadi = posaljiPaket(op, paket, &popunjeno) &&
                           mreza_posaljiSve(op->socket, poruka.dinamicka, (int)poruka.duzina) == 1;
                free(poruka.dinamicka);
            } else {
                if (popunjeno + (int)poruka.duzina > PAKET_TS) {
                    vezaRadi = posaljiPaket(op, paket, &popunjeno);
                }
                memcpy(paket + popunjeno, poruka.ugradjena, poruka.duzina);
                popunjeno += (int)poruka.duzina;
            }
            if (vezaRadi) {
                ima = pb_pokusajCitanje(&op->izlazni, &poruka);
            }
        }
        if (vezaRadi) {
            vezaRadi = posaljiPaket(op, paket, &popunjeno);
        }
    }

    free(paket);
    return 0;
}

/* Oslobadja velike poruke koje su ostale neposlate u izlaznom baferu. */
static void isprazniIzlazni(Operater* op)
{
    PorukaOperateru poruka;
    while (pb_pokusajCitanje(&op->izlazni, &poruka)) {
        free(poruka.dinamicka);
    }
}

/* Uklanja operatera iz liste (ako je u njoj) i zaustavlja njegovu nit TS (koraci 2 i 3 odjave). */
static void zaustavi(Operater* op)
{
    if (op->cvor != NULL) {
        lista_ukloni(&g_operateri, op->cvor);
        op->cvor = NULL;
        InterlockedDecrement(&g_brojPovezanih);
    }
    if (op->nitTS != NULL) {
        shutdown(op->socket, SD_BOTH);
        InterlockedExchange(&op->kraj, 1);
        pb_probudi(&op->izlazni);
        WaitForSingleObject(op->nitTS, INFINITE);
        CloseHandle(op->nitTS);
        op->nitTS = NULL;
    }
}

/* Zatvara socket i oslobadja sve sto pripada operateru (korak 4 odjave). Nit TS mora biti zaustavljena. */
static void oslobodi(Operater* op)
{
    isprazniIzlazni(op);
    pb_unisti(&op->izlazni);
    closesocket(op->socket);
    free(op);
}

/* Upisuje poruku u izlazni bafer; ako ne uspe, operater se izbacuje kao spor. Vraca 1 ako je upisano. */
static int upisiIliIzbaci(Operater* op, const PorukaOperateru* poruka)
{
    int rezultat = pb_upisi(&op->izlazni, poruka);
    if (rezultat == 1) {
        return 1;
    }
    printf("[Operateri] operater %d je spor (izlazni bafer pun), izbacuje se\n", op->id);
    zaustavi(op);
    op->izbacen = 1;    /* struktura se oslobadja kada TOP posalje ODJAVA */
    return 0;
}

/* Upisuje celu listu alarma kao poruku LISTA_ALARMA. */
static void upisiListu(Operater* op, const char* lista, uint32_t duzina)
{
    PorukaOperateru poruka;
    poruka.duzina = ZAGLAVLJE_VELICINA + duzina;
    poruka.dinamicka = (char*)malloc(poruka.duzina);
    if (poruka.dinamicka == NULL) {
        printf("[Operateri] nema memorije za listu alarma\n");
        return;
    }
    poruke_upisiU32(poruka.dinamicka, duzina);
    poruka.dinamicka[4] = (char)PORUKA_LISTA_ALARMA;
    memcpy(poruka.dinamicka + ZAGLAVLJE_VELICINA, lista, duzina);
    if (!upisiIliIzbaci(op, &poruka)) {
        free(poruka.dinamicka);
    }
}

void operateri_inicijalizuj(void)
{
    lista_inicijalizuj(&g_operateri);
    g_brojPovezanih = 0;
}

Operater* operateri_napravi(SOCKET socket, int32_t id)
{
    DWORD timeout = SEND_TIMEOUT_MS;
    Operater* op = (Operater*)malloc(sizeof(Operater));
    if (op == NULL) {
        printf("[Operateri] nema memorije za operatera\n");
        return NULL;
    }
    if (!pb_inicijalizuj(&op->izlazni, IZLAZNI_BAFER_POCETNO, IZLAZNI_BAFER_MAX, sizeof(PorukaOperateru))) {
        free(op);
        return NULL;
    }
    if (setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
        printf("[Operateri] setsockopt(SO_SNDTIMEO) greska %d\n", WSAGetLastError());
    }
    op->id = id;
    op->socket = socket;
    op->kraj = 0;
    op->cvor = NULL;
    op->izbacen = 0;
    op->nitTS = CreateThread(NULL, 0, nitTS, op, 0, NULL);
    if (op->nitTS == NULL) {
        printf("[Operateri] CreateThread(TS) greska %lu\n", GetLastError());
        pb_unisti(&op->izlazni);
        free(op);
        return NULL;
    }
    return op;
}

void operateri_connect(const Zahtev* zahtev, const char* lista, uint32_t duzina)
{
    Operater* op = zahtev->operater;
    if (op->izbacen) {
        return;
    }
    if (op->cvor == NULL) {
        op->cvor = lista_dodajNaKraj(&g_operateri, op);
        if (op->cvor == NULL) {
            return;
        }
        InterlockedIncrement(&g_brojPovezanih);
        printf("[Operateri] operater %d povezan (ukupno %d)\n", op->id, lista_broj(&g_operateri));
    }
    upisiListu(op, lista, duzina);
}

void operateri_getActiveAlarms(const Zahtev* zahtev, const char* lista, uint32_t duzina)
{
    Operater* op = zahtev->operater;
    if (op->cvor == NULL) {
        return;     /* nije poslao Connect() ili je izbacen */
    }
    upisiListu(op, lista, duzina);
}

void operateri_odjava(const Zahtev* zahtev)
{
    Operater* op = zahtev->operater;
    int bioPovezan = op->cvor != NULL;
    zaustavi(op);
    oslobodi(op);
    if (bioPovezan) {
        printf("[Operateri] operater %d odjavljen (ostalo %d)\n", zahtev->operaterId, lista_broj(&g_operateri));
    }
}

void operateri_posaljiSvima(uint8_t tip, const Alarm* alarm)
{
    PorukaOperateru poruka;
    CvorListe* cvor = g_operateri.glava;

    if (cvor == NULL) {
        return;
    }
    poruka.duzina = ZAGLAVLJE_VELICINA + ALARM_VELICINA;
    poruka.dinamicka = NULL;
    poruke_upisiU32(poruka.ugradjena, ALARM_VELICINA);
    poruka.ugradjena[4] = (char)tip;
    poruke_upisiAlarm(poruka.ugradjena + ZAGLAVLJE_VELICINA, alarm);

    while (cvor != NULL) {
        CvorListe* sledeci = cvor->sledeci;     /* cvor se brise ako je operater spor */
        upisiIliIzbaci((Operater*)cvor->vrednost, &poruka);
        cvor = sledeci;
    }
}

void operateri_odjaviSve(void)
{
    while (g_operateri.glava != NULL) {
        Operater* op = (Operater*)g_operateri.glava->vrednost;
        zaustavi(op);
        oslobodi(op);
    }
}

int operateri_broj(void)
{
    return (int)InterlockedCompareExchange(&g_brojPovezanih, 0, 0);
}
