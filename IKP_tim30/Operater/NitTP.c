#include "NitTP.h"
#include "Protokol.h"
#include "Poruke.h"

#include <stdio.h>
#include <stdlib.h>

/* Naziv stanja alarma za ispis. */
static const char* nazivStanja(uint8_t stanje)
{
    switch (stanje) {
    case STANJE_AKTIVAN_NEPOTVRDJEN: return "aktivan nepotvrdjen";
    case STANJE_AKTIVAN_POTVRDJEN:   return "aktivan potvrdjen";
    case STANJE_NESTAO_NEPOTVRDJEN:  return "nestao nepotvrdjen";
    default:                         return "?";
    }
}

/* Naziv poruke za ispis. */
static const char* nazivPoruke(uint8_t tip)
{
    switch (tip) {
    case PORUKA_NOVI_ALARM:      return "NOVI ALARM";
    case PORUKA_PROMENA_STANJA:  return "PROMENA STANJA";
    case PORUKA_BRISANJE_ALARMA: return "BRISANJE ALARMA";
    default:                     return "?";
    }
}

/*
 * Da li je promenu izazvalo merenje (a ne Acknowledge). Samo tada vremeMerenja oznacava trenutak
 * merenja koje je promenu izazvalo, pa kasnjenje ima smisla. Promene od potvrde: aktivan -> potvrdjen
 * (novo stanje je potvrdjen) i nestao -> brisanje (obrisan alarm je bio nestao).
 */
static int izazvanoMerenjem(uint8_t tip, uint8_t stanje)
{
    switch (tip) {
    case PORUKA_NOVI_ALARM:      return 1;
    case PORUKA_PROMENA_STANJA:  return stanje != STANJE_AKTIVAN_POTVRDJEN;
    case PORUKA_BRISANJE_ALARMA: return stanje == STANJE_AKTIVAN_POTVRDJEN;
    default:                     return 0;
    }
}

#define BROJ_KORPI 1024

/* Kasnjenje od merenja (vremeMerenja = QPC na RTU-u) do sada, u ms. Vazi samo na istom racunaru. */
static double kasnjenjeMs(const ParametriTP* p, int64_t vremeMerenja)
{
    LARGE_INTEGER sada;
    QueryPerformanceCounter(&sada);
    return (double)(sada.QuadPart - vremeMerenja) * 1000.0 / (double)p->frekvencija;
}

/* Upisuje kasnjenje u statistiku (min, max, zbir za prosek). */
static void zabeleziKasnjenje(ParametriTP* p, double ms)
{
    if (p->brojMerenih == 0 || ms < p->minKasnjenjeMs) p->minKasnjenjeMs = ms;
    if (p->brojMerenih == 0 || ms > p->maxKasnjenjeMs) p->maxKasnjenjeMs = ms;
    p->zbirKasnjenjaMs += ms;
    p->brojMerenih++;
}

/* Ubacuje alarm u lokalnu listu ili mu menja podatke ako vec postoji. */
static void zapamtiAlarm(ParametriTP* p, const Alarm* a)
{
    Alarm* postojeci = (Alarm*)hm_nadji(&p->alarmi, a->alarmId);
    if (postojeci != NULL) {
        *postojeci = *a;
        return;
    }
    postojeci = (Alarm*)malloc(sizeof(Alarm));
    if (postojeci == NULL) {
        printf("[TP] nema memorije za alarm\n");
        return;
    }
    *postojeci = *a;
    if (hm_ubaci(&p->alarmi, a->alarmId, postojeci) != 1) {
        free(postojeci);
    }
}

/* LISTA_ALARMA: lokalna lista se zamenjuje listom sa servera. */
static void obradiListu(ParametriTP* p, const char* podaci, uint32_t duzina)
{
    uint32_t broj, i;
    if (duzina < 4) {
        printf("[TP] neispravna lista alarma\n");
        return;
    }
    broj = poruke_citajU32(podaci);
    if (duzina != poruke_velicinaListe(broj)) {
        printf("[TP] neispravna lista alarma (%u alarma, %u B)\n", broj, duzina);
        return;
    }
    p->brojListi++;
    hm_unisti(&p->alarmi, free);
    if (!hm_inicijalizuj(&p->alarmi, BROJ_KORPI)) {
        printf("[TP] nema memorije za listu alarma\n");
        return;
    }
    if (!p->tiho) {
        printf("--- Lista alarma (%u) ---\n", broj);
    }
    for (i = 0; i < broj; i++) {
        Alarm a;
        poruke_citajAlarm(podaci + 4 + i * ALARM_VELICINA, &a);
        zapamtiAlarm(p, &a);
        if (!p->tiho) {
            printf("  alarm %d, tacka %d, vrednost %.2f, %s\n", a.alarmId, a.point, a.vrednost, nazivStanja(a.stanje));
        }
    }
    if (!p->tiho) {
        printf("-------------------------\n");
    }
}

/* NOVI_ALARM, PROMENA_STANJA ili BRISANJE_ALARMA: menja lokalnu listu, prikazuje i meri kasnjenje. */
static void obradiPromenu(ParametriTP* p, uint8_t tip, const char* podaci, uint32_t duzina)
{
    Alarm a;
    int merljivo;
    double ms;
    if (duzina != ALARM_VELICINA) {
        printf("[TP] neispravna poruka tipa %u\n", (unsigned)tip);
        return;
    }
    poruke_citajAlarm(podaci, &a);
    if (tip == PORUKA_BRISANJE_ALARMA) {
        free(hm_obrisi(&p->alarmi, a.alarmId));
        p->brojBrisanja++;
    } else {
        zapamtiAlarm(p, &a);
        if (tip == PORUKA_NOVI_ALARM) p->brojNovih++;
        else p->brojPromena++;
    }

    merljivo = izazvanoMerenjem(tip, a.stanje);
    if (!p->tiho) {
        printf("%-15s alarm %d, tacka %d, vrednost %.2f, %s",
               nazivPoruke(tip), a.alarmId, a.point, a.vrednost, nazivStanja(a.stanje));
        if (merljivo) {
            printf(", kasnjenje %.3f ms\n", kasnjenjeMs(p, a.vremeMerenja));
        } else {
            printf(" (potvrda)\n");
        }
    }
    if (merljivo) {
        ms = kasnjenjeMs(p, a.vremeMerenja);    /* posle prikaza */
        zabeleziKasnjenje(p, ms);
    }
}

int tp_inicijalizuj(ParametriTP* p, SOCKET socket, int tiho)
{
    LARGE_INTEGER frekvencija;
    if (!hm_inicijalizuj(&p->alarmi, BROJ_KORPI)) {
        return 0;
    }
    QueryPerformanceFrequency(&frekvencija);
    p->socket = socket;
    p->tiho = tiho;
    p->frekvencija = frekvencija.QuadPart;
    p->brojListi = 0;
    p->brojNovih = 0;
    p->brojPromena = 0;
    p->brojBrisanja = 0;
    p->brojMerenih = 0;
    p->minKasnjenjeMs = 0.0;
    p->maxKasnjenjeMs = 0.0;
    p->zbirKasnjenjaMs = 0.0;
    return 1;
}

void tp_unisti(ParametriTP* p)
{
    hm_unisti(&p->alarmi, free);
}

DWORD WINAPI nitTP(LPVOID parametar)
{
    ParametriTP* p = (ParametriTP*)parametar;

    for (;;) {
        uint8_t tip = 0;
        char* podaci = NULL;
        uint32_t duzina = 0;
        int rezultat = mreza_primiPoruku(p->socket, &tip, &podaci, &duzina);
        if (rezultat != 1) {
            break;
        }
        switch (tip) {
        case PORUKA_LISTA_ALARMA:
            obradiListu(p, podaci, duzina);
            break;
        case PORUKA_NOVI_ALARM:
        case PORUKA_PROMENA_STANJA:
        case PORUKA_BRISANJE_ALARMA:
            obradiPromenu(p, tip, podaci, duzina);
            break;
        default:
            printf("[TP] nepoznata poruka tipa %u\n", (unsigned)tip);
            break;
        }
        free(podaci);
    }

    printf(p->tiho ? "[TP] veza sa serverom je zatvorena\n"
                   : "[TP] veza sa serverom je zatvorena, pritisni ENTER za kraj\n");
    return 0;
}

void tp_ispisiStatistiku(const ParametriTP* p)
{
    printf("[Operater] primljeno: liste %ld, novi %ld, promene %ld, brisanja %ld; alarma na lokalnoj listi %d\n",
           p->brojListi, p->brojNovih, p->brojPromena, p->brojBrisanja, hm_broj(&p->alarmi));
    if (p->brojMerenih > 0) {
        printf("[Operater] kasnjenje merenje -> prikaz (%ld poruka): min %.3f ms, prosek %.3f ms, max %.3f ms\n",
               p->brojMerenih, p->minKasnjenjeMs, p->zbirKasnjenjaMs / p->brojMerenih, p->maxKasnjenjeMs);
    }
}
