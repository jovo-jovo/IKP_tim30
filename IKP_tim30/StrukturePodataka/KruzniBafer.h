#ifndef KRUZNI_BAFER_H
#define KRUZNI_BAFER_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

/*
 * Thread-safe kruzni bafer fiksne velicine (proizvodjac-potrosac). Elementi se kopiraju.
 * Zastita: kriticna sekcija (glava, rep, broj) i dva semafora: semPodaci (ima podataka)
 * i semMesta (slobodna mesta). Na serveru: bafer merenja (TR -> TOZ) i bafer zahteva (TOP -> TOZ).
 */
typedef struct {
    char* podaci;
    int velicinaElementa;
    int kapacitet;
    int glava;
    int rep;
    int broj;
    CRITICAL_SECTION cs;
    HANDLE semPodaci;
    HANDLE semMesta;
} KruzniBafer;

/*
 * Pravi prazan bafer.
 * kb               - bafer koji se inicijalizuje
 * kapacitet        - najveci broj elemenata
 * velicinaElementa - velicina jednog elementa u bajtovima
 * Vraca: 1 ako je uspelo, 0 ako su parametri neispravni ili nema resursa.
 */
int kb_inicijalizuj(KruzniBafer* kb, int kapacitet, int velicinaElementa);

/*
 * Oslobadja memoriju, semafore i kriticnu sekciju bafera. Poziva se kada ga nijedna nit vise ne koristi.
 */
void kb_unisti(KruzniBafer* kb);

/*
 * Upisuje kopiju elementa; ako je bafer pun, ceka slobodno mesto (bez aktivnog cekanja).
 * kraj - dogadjaj za kraj: ako se postavi dok nit ceka, upis se odustaje; NULL = ceka dok ne bude mesta
 * Vraca: 1 ako je upisano, 0 ako je postavljen dogadjaj za kraj.
 */
int kb_upisi(KruzniBafer* kb, const void* element, HANDLE kraj);

/*
 * Upisuje kopiju elementa ako ima mesta, bez cekanja.
 * Vraca: 1 ako je upisano, 0 ako je bafer pun.
 */
int kb_pokusajUpis(KruzniBafer* kb, const void* element);

/*
 * Cita element sa pocetka; ako je bafer prazan, ceka podatak (bez aktivnog cekanja).
 * kraj - dogadjaj za kraj (kao kod kb_upisi) ili NULL
 * Vraca: 1 ako je element procitan, 0 ako je postavljen dogadjaj za kraj.
 */
int kb_citaj(KruzniBafer* kb, void* element, HANDLE kraj);

/*
 * Cita element sa pocetka ako ga ima, bez cekanja.
 * Vraca: 1 ako je element procitan, 0 ako je bafer prazan.
 */
int kb_pokusajCitanje(KruzniBafer* kb, void* element);

/*
 * Skida element posle cekanja koje je pozivalac sam uradio na kb->semPodaci (npr. TOZ sa
 * WaitForMultipleObjects nad vise bafera). Oslobadja jedno mesto (semMesta).
 */
void kb_uzmiPosleCekanja(KruzniBafer* kb, void* element);

/*
 * Vraca trenutni broj elemenata u baferu.
 */
int kb_broj(KruzniBafer* kb);

#endif
