#ifndef ALARMI_H
#define ALARMI_H

#include <stdint.h>
#include "Protokol.h"
#include "HashMapa.h"

/*
 * Logika alarma: HashMapa tacaka (point -> Tacka) i HashMapa alarma (alarmId -> Alarm),
 * sa tabelom prelaza iz dizajna (Dopune 1). Nije thread-safe: koristi je samo nit TOZ.
 */
typedef struct {
    HashMapa tacke;
    HashMapa alarmi;
    int32_t  sledeciAlarmId;     /* brojac alarmId, pocinje od 1 */
    long     brojNepoznatihTacaka;   /* odbacena merenja za point kog nema u konfiguraciji */
} Alarmi;

/*
 * Pravi prazne mape tacaka i alarma i postavlja brojac alarmId na 1.
 * Vraca: 1 ako je uspelo, 0 ako nema memorije.
 */
int alarmi_inicijalizuj(Alarmi* a);

/*
 * Ucitava granice i histerezis tacaka iz fajla (vidi tacke_ucitaj).
 * Vraca: broj ucitanih tacaka ili -1 ako ucitavanje nije uspelo (server se tada ne pokrece).
 */
int alarmi_ucitajTacke(Alarmi* a, const char* putanja);

/*
 * Dodaje jednu tacku bez fajla (koristi se u testovima).
 * Vraca: 1 ako je dodata, 0 ako su granice neispravne, point vec postoji ili nema memorije.
 */
int alarmi_dodajTacku(Alarmi* a, int32_t point, double donja, double gornja, double histerezis);

/*
 * Oslobadja sve alarme, sve tacke i obe mape.
 */
void alarmi_unisti(Alarmi* a);

/*
 * Obradjuje merenje po tabeli prelaza: izlazak iz granica (v > G ili v < D) pravi novi alarm ili
 * vraca nestao alarm u aktivan; povratak u granice uz histerezis (D + H < v < G - H) aktivan alarm
 * prevodi u nestao, a potvrdjen brise. Merenje za nepoznat point se odbacuje.
 * merenje - primljeno merenje
 * promena - izlaz: alarm posle promene (vazi samo ako je povratna vrednost razlicita od 0)
 * Vraca: PORUKA_NOVI_ALARM, PORUKA_PROMENA_STANJA ili PORUKA_BRISANJE_ALARMA ako se nesto promenilo,
 *        0 ako nema promene (tada se operaterima nista ne salje).
 */
int alarmi_obradiMerenje(Alarmi* a, const Merenje* merenje, Alarm* promena);

/*
 * Obradjuje Acknowledge(alarmId): aktivan nepotvrdjen -> aktivan potvrdjen, nestao nepotvrdjen ->
 * brisanje. Potvrda nepostojeceg ili vec potvrdjenog alarma se ignorise.
 * promena - izlaz: alarm posle promene (vazi samo ako je povratna vrednost razlicita od 0)
 * Vraca: PORUKA_PROMENA_STANJA ili PORUKA_BRISANJE_ALARMA, ili 0 ako nema promene.
 */
int alarmi_potvrdi(Alarmi* a, int32_t alarmId, Alarm* promena);

/*
 * Pravi podatke poruke LISTA_ALARMA: broj alarma, pa svi alarmi sa liste (aktivni nepotvrdjeni,
 * aktivni potvrdjeni i nestali nepotvrdjeni).
 * podaci - izlaz: bafer u dinamickoj memoriji (pozivalac ga oslobadja sa free)
 * duzina - izlaz: duzina bafera
 * Vraca: 1 ako je uspelo, 0 ako nema memorije.
 */
int alarmi_napraviListu(const Alarmi* a, char** podaci, uint32_t* duzina);

/*
 * Vraca broj alarma na listi.
 */
int alarmi_brojAlarma(const Alarmi* a);

#endif
