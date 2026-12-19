#include "Tacke.h"

#include <stdio.h>
#include <stdlib.h>

#define MAX_DUZINA_REDA 256

int tacke_proveriGranice(double donja, double gornja, double histerezis)
{
    if (histerezis < 0.0) {
        return 0;
    }
    return donja + histerezis < gornja - histerezis;
}

/* Da li je red prazan ili komentar (pocinje sa #). */
static int preskociRed(const char* red)
{
    while (*red == ' ' || *red == '\t') {
        red++;
    }
    return *red == '\0' || *red == '\n' || *red == '\r' || *red == '#';
}

int tacke_ucitaj(const char* putanja, HashMapa* tacke)
{
    FILE* fajl = NULL;
    char red[MAX_DUZINA_REDA];
    int brojReda = 0;
    int brojTacaka = 0;

    if (fopen_s(&fajl, putanja, "r") != 0 || fajl == NULL) {
        printf("[Tacke] ne mogu da otvorim fajl %s\n", putanja);
        return -1;
    }

    while (fgets(red, sizeof(red), fajl) != NULL) {
        int point;
        double donja, gornja, histerezis;
        char visak;
        int procitano;
        Tacka* tacka;

        brojReda++;
        if (preskociRed(red)) {
            continue;
        }

        procitano = sscanf_s(red, "%d %lf %lf %lf %c", &point, &donja, &gornja, &histerezis, &visak, 1);
        if (procitano != 4) {
            printf("[Tacke] %s, red %d: ocekivano 'point donja gornja histerezis'\n", putanja, brojReda);
            fclose(fajl);
            return -1;
        }
        if (!tacke_proveriGranice(donja, gornja, histerezis)) {
            printf("[Tacke] %s, red %d: tacka %d nema ispravne granice (mora H >= 0 i D + H < G - H)\n",
                   putanja, brojReda, point);
            fclose(fajl);
            return -1;
        }
        if (hm_nadji(tacke, point) != NULL) {
            printf("[Tacke] %s, red %d: tacka %d se ponavlja\n", putanja, brojReda, point);
            fclose(fajl);
            return -1;
        }

        tacka = (Tacka*)malloc(sizeof(Tacka));
        if (tacka == NULL) {
            printf("[Tacke] nema memorije\n");
            fclose(fajl);
            return -1;
        }
        tacka->point = point;
        tacka->donja = donja;
        tacka->gornja = gornja;
        tacka->histerezis = histerezis;
        tacka->alarm = NULL;
        if (hm_ubaci(tacke, point, tacka) != 1) {
            free(tacka);
            fclose(fajl);
            return -1;
        }
        brojTacaka++;
    }

    fclose(fajl);
    if (brojTacaka == 0) {
        printf("[Tacke] %s ne sadrzi nijednu tacku\n", putanja);
        return -1;
    }
    return brojTacaka;
}

void tacke_oslobodi(HashMapa* tacke)
{
    hm_unisti(tacke, free);
}
