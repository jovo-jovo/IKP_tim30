#ifndef TESTOVI_H
#define TESTOVI_H

#include <stdio.h>

extern int g_brojProvera;
extern int g_brojPalih;

#define PROVERI(uslov)                                                          \
    do {                                                                        \
        g_brojProvera++;                                                        \
        if (!(uslov)) {                                                         \
            g_brojPalih++;                                                      \
            printf("    PAO: %s  (%s:%d)\n", #uslov, __FILE__, __LINE__);       \
        }                                                                       \
    } while (0)

/* Testovi zajednickih biblioteka: svaka funkcija testira jednu strukturu ili modul. */
/* Serijalizacija: redosled bajtova (big endian), double, merenje i alarm. */
void test_poruke(void);
/* Slanje i prijem poruka preko lokalne TCP veze (i poruka koja stize u delovima). */
void test_mreza(void);

/* Kruzni bafer: upis, citanje, pun i prazan bafer, prelaz preko kraja niza, dogadjaj za kraj. */
void test_kruzniBafer(void);
/* Kruzni bafer: dva proizvodjaca i jedan potrosac; nijedan element se ne gubi i redosled je ocuvan. */
void test_kruzniBaferNiti(void);

/* HashMapa: ubacivanje, pretraga, brisanje, duplikat, prolazak i kolizije u jednoj korpi. */
void test_hashMapa(void);

/* Lista: dodavanje, uklanjanje (pocetak, sredina, kraj), pretraga i prolazak u oba smera. */
void test_lista(void);

/* ProsirivBafer: rast sa prelazom preko kraja niza, granica rasta i budjenje bez podatka. */
void test_prosirivBafer(void);
/* ProsirivBafer: upisivac i citalac u posebnim nitima; sve stigne redom. */
void test_prosirivBaferNiti(void);

/* Tacke: provera granica i ucitavanje fajla tacaka (ispravni i neispravni redovi). */
void test_tacke(void);
/* Alarmi: tabela prelaza, potvrde i lista alarma. */
void test_alarmi(void);

#endif
