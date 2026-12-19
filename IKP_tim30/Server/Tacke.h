#ifndef TACKE_H
#define TACKE_H

#include <stdint.h>
#include "Protokol.h"
#include "HashMapa.h"

/* Tacka: granice i histerezis (iz tacke.txt) i pokazivac na njen alarm (NULL ako ga nema). */
typedef struct {
    int32_t point;
    double  donja;
    double  gornja;
    double  histerezis;
    Alarm*  alarm;
} Tacka;

/*
 * Proverava granice tacke: histerezis nije negativan i D + H < G - H, inace se vrednost
 * nikad ne bi vratila u granice i alarm nikad ne bi nestao.
 * Vraca: 1 ako su granice ispravne, 0 ako nisu.
 */
int tacke_proveriGranice(double donja, double gornja, double histerezis);

/*
 * Ucitava tacke iz tekstualnog fajla, jedna po redu: "point donja gornja histerezis".
 * Prazni redovi i redovi koji pocinju sa # se preskacu. Za svaku tacku pravi Tacka i ubacuje je
 * u mapu (kljuc point). Neispravan red, neispravne granice ili ponovljen point prekidaju ucitavanje.
 * putanja - putanja do fajla
 * tacke   - inicijalizovana HashMapa u koju se ubacuju tacke
 * Vraca: broj ucitanih tacaka ili -1 ako fajl ne moze da se otvori, ima gresku ili nema tacaka.
 */
int tacke_ucitaj(const char* putanja, HashMapa* tacke);

/*
 * Oslobadja sve tacke i mapu. Alarme tacaka ne oslobadja (oni su u HashMapi alarma).
 */
void tacke_oslobodi(HashMapa* tacke);

#endif
