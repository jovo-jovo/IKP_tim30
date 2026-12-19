#ifndef PROSIRIV_BAFER_H
#define PROSIRIV_BAFER_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

/*
 * Thread-safe kruzni bafer koji raste po potrebi (udvostrucava se) do najveceg kapaciteta.
 * Upis nikad ne ceka: kada je bafer na najvecem kapacitetu i pun, upis vraca 0.
 * Na serveru je to izlazni bafer operatera: TOZ upisuje, nit TS cita.
 * Zastita: kriticna sekcija (glava, rep, broj, niz) i semafor "ima podataka".
 */
typedef struct {
    char* podaci;
    int velicinaElementa;
    int kapacitet;
    int maxKapacitet;
    int glava;
    int rep;
    int broj;
    CRITICAL_SECTION cs;
    HANDLE semPodaci;
} ProsirivBafer;

/*
 * Pravi prazan bafer.
 * pb               - bafer koji se inicijalizuje
 * pocetniKapacitet - broj elemenata za koji se memorija zauzima odmah
 * maxKapacitet     - najveci broj elemenata (granica rasta)
 * velicinaElementa - velicina jednog elementa u bajtovima
 * Vraca: 1 ako je uspelo, 0 ako su parametri neispravni ili nema resursa.
 */
int pb_inicijalizuj(ProsirivBafer* pb, int pocetniKapacitet, int maxKapacitet, int velicinaElementa);

/*
 * Oslobadja memoriju, semafor i kriticnu sekciju bafera. Elementi koji su ostali u baferu se
 * ne oslobadjaju: ako sadrze pokazivace, pozivalac ih prvo isprazni sa pb_pokusajCitanje.
 */
void pb_unisti(ProsirivBafer* pb);

/*
 * Upisuje kopiju elementa na kraj bafera; ako je bafer pun, prvo ga udvostruci. Nikad ne ceka.
 * Vraca: 1 ako je upisano, 0 ako je bafer pun na najvecem kapacitetu, -1 ako nema memorije za rast.
 */
int pb_upisi(ProsirivBafer* pb, const void* element);

/*
 * Ceka (bez aktivnog cekanja) dok u baferu ne bude podataka ili dok ga neko ne probudi sa pb_probudi.
 * Posle povratka pozivalac proveri svoju zastavicu za kraj, pa pozove pb_uzmiPosleCekanja.
 * Vraca: 1 ako je cekanje uspelo, 0 ako je WaitForSingleObject vratio gresku.
 */
int pb_cekaj(ProsirivBafer* pb);

/*
 * Skida element sa pocetka bafera posle uspesnog pb_cekaj.
 * Vraca: 1 ako je element procitan, 0 ako je bafer prazan (budjenje sa pb_probudi).
 */
int pb_uzmiPosleCekanja(ProsirivBafer* pb, void* element);

/*
 * Skida element sa pocetka bafera ako ga ima, bez cekanja.
 * Vraca: 1 ako je element procitan, 0 ako je bafer prazan.
 */
int pb_pokusajCitanje(ProsirivBafer* pb, void* element);

/*
 * Budi nit koja ceka u pb_cekaj, bez upisa podatka. Koristi se pri gasenju niti citaoca.
 */
void pb_probudi(ProsirivBafer* pb);

/*
 * Vraca trenutni broj elemenata u baferu.
 */
int pb_broj(ProsirivBafer* pb);

/*
 * Vraca trenutni kapacitet bafera (broj elemenata za koje je memorija zauzeta).
 */
int pb_kapacitet(ProsirivBafer* pb);

#endif
