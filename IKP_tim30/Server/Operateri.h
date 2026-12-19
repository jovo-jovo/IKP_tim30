#ifndef OPERATERI_H
#define OPERATERI_H

#include <stdint.h>
#include "Mreza.h"
#include "Protokol.h"
#include "Zahtev.h"
#include "Lista.h"
#include "ProsirivBafer.h"

/* Izlazni bafer operatera raste do ove granice (dizajn, Dopune 2: spor operater). */
#define IZLAZNI_BAFER_POCETNO   256
#define IZLAZNI_BAFER_MAX       10000

/* Poruka spremna za slanje (zaglavlje + podaci). Mala poruka (alarm) je u samom elementu,
 * velika (lista alarma) je u dinamickoj memoriji koju oslobadja nit TS posle slanja. */
typedef struct {
    uint32_t duzina;
    char*    dinamicka;
    char     ugradjena[ZAGLAVLJE_VELICINA + ALARM_VELICINA];
} PorukaOperateru;

/* Operater na serveru. Pravi ga TOP kada prihvati vezu; menja ga i oslobadja samo TOZ. */
struct Operater {
    int32_t        id;
    SOCKET         socket;
    ProsirivBafer  izlazni;     /* TOZ upisuje, TS cita */
    HANDLE         nitTS;
    volatile LONG  kraj;        /* zastavica za kraj niti TS */
    CvorListe*     cvor;        /* cvor u listi operatera; NULL pre Connect() i posle izbacivanja */
    int            izbacen;     /* TOZ ga je izbacio kao sporog i ceka ODJAVA od TOP-a */
};

/*
 * Inicijalizuje praznu listu operatera. Poziva main pre pokretanja niti.
 */
void operateri_inicijalizuj(void);

/*
 * Pravi strukturu operatera za prihvacenu vezu: izlazni bafer i nit TS. Poziva je TOP.
 * Operater jos nije u listi operatera; u nju ga dodaje TOZ kada stigne Connect().
 * socket - accepted socket operatera (blokirajuci); struktura ga preuzima
 * id     - redni broj operatera (za ispis)
 * Vraca: novu strukturu ili NULL ako nema resursa (tada pozivalac zatvara socket).
 */
Operater* operateri_napravi(SOCKET socket, int32_t id);

/*
 * Obrada Connect(): dodaje operatera u listu (ako vec nije) i u njegov izlazni bafer upisuje
 * celu listu alarma. Poziva je samo TOZ.
 * zahtev - zahtev iz bafera zahteva (operater u zahtev->operater)
 * lista  - podaci poruke LISTA_ALARMA (broj alarma, pa alarmi)
 * duzina - duzina podataka u bajtovima
 */
void operateri_connect(const Zahtev* zahtev, const char* lista, uint32_t duzina);

/*
 * Obrada GetActiveAlarms(): ponovo upisuje celu listu alarma operateru koji je povezan
 * (posle Connect()). Zahtev operatera koji nije poslao Connect() se ignorise. Poziva je samo TOZ.
 */
void operateri_getActiveAlarms(const Zahtev* zahtev, const char* lista, uint32_t duzina);

/*
 * Obrada ODJAVA (TOP je video da je veza zatvorena): uklanja operatera iz liste, zaustavlja
 * njegovu nit TS, zatvara socket i oslobadja strukturu. ODJAVA je poslednji zahtev koji TOP
 * salje za tog operatera, pa se struktura oslobadja tacno jednom. Poziva je samo TOZ.
 */
void operateri_odjava(const Zahtev* zahtev);

/*
 * Salje novi alarm, promenu stanja ili brisanje alarma svim operaterima iz liste: upisuje poruku
 * u izlazni bafer svakog operatera i ne ceka. Operater ciji je bafer pun (IZLAZNI_BAFER_MAX)
 * izbacuje se kao spor. Poziva je samo TOZ.
 * tip   - PORUKA_NOVI_ALARM, PORUKA_PROMENA_STANJA ili PORUKA_BRISANJE_ALARMA
 * alarm - alarm posle promene
 */
void operateri_posaljiSvima(uint8_t tip, const Alarm* alarm);

/*
 * Pri gasenju servera zaustavlja i oslobadja operatere koji su jos u listi. Poziva je TOZ
 * pre nego sto zavrsi.
 */
void operateri_odjaviSve(void);

/*
 * Vraca broj operatera u listi (povezanih posle Connect()).
 */
int operateri_broj(void);

#endif
