#ifndef NIT_TP_H
#define NIT_TP_H

#include "Mreza.h"
#include "HashMapa.h"

/* Parametri i statistika niti TP. Statistiku menja samo TP; main je cita tek posle zavrsetka niti. */
typedef struct {
    SOCKET   socket;
    int      tiho;              /* 1: ne ispisuje svaku poruku (stress test) */
    HashMapa alarmi;            /* lokalna lista alarma: alarmId -> Alarm (koristi je samo TP) */
    LONGLONG frekvencija;       /* QueryPerformanceFrequency */

    long     brojListi;
    long     brojNovih;
    long     brojPromena;
    long     brojBrisanja;

    long     brojMerenih;       /* poruke izazvane merenjem, za koje se meri kasnjenje */
    double   minKasnjenjeMs;
    double   maxKasnjenjeMs;
    double   zbirKasnjenjaMs;
} ParametriTP;

/*
 * Postavlja parametre niti TP, pravi praznu lokalnu listu alarma i nulira statistiku.
 * p      - parametri koji se inicijalizuju
 * socket - socket povezan na server (port za operatere)
 * tiho   - 1 ako se poruke ne ispisuju pojedinacno
 * Vraca: 1 ako je uspelo, 0 ako nema memorije.
 */
int tp_inicijalizuj(ParametriTP* p, SOCKET socket, int tiho);

/*
 * Oslobadja lokalnu listu alarma. Poziva se posle zavrsetka niti TP.
 */
void tp_unisti(ParametriTP* p);

/*
 * Nit TP: prima poruke od servera i vodi lokalnu listu alarma: LISTA_ALARMA zamenjuje celu listu,
 * NOVI_ALARM dodaje alarm, PROMENA_STANJA menja stanje, BRISANJE_ALARMA uklanja alarm.
 * Prikazuje poruke i za svaku promenu izazvanu merenjem racuna kasnjenje od merenja do prikaza
 * (QueryPerformanceCounter sada minus vremeMerenja iz alarma). Zavrsava kada server zatvori vezu.
 * parametar - pokazivac na ParametriTP (vlasnik je main)
 * Vraca: 0.
 */
DWORD WINAPI nitTP(LPVOID parametar);

/*
 * Ispisuje broj primljenih poruka i kasnjenje od merenja do prikaza (min, prosek, max).
 */
void tp_ispisiStatistiku(const ParametriTP* p);

#endif
