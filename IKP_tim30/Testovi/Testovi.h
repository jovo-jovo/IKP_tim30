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

void test_poruke(void);
void test_mreza(void);

void test_kruzniBafer(void);
void test_kruzniBaferNiti(void);

void test_hashMapa(void);

void test_tacke(void);
void test_alarmi(void);

#endif
