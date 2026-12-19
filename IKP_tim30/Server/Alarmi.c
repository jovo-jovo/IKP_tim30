
#include "Alarmi.h"
#include "Tacke.h"
#include "Poruke.h"

#include <stdio.h>
#include <stdlib.h>

#define BROJ_KORPI 4096

typedef struct {
    char* pozicija;
} KontekstListe;

/* Posetilac za hm_zaSvaki: upisuje jedan alarm u poruku LISTA_ALARMA. */
static void upisiUListu(int kljuc, void* vrednost, void* kontekst)
{
    KontekstListe* k = (KontekstListe*)kontekst;
    (void)kljuc;
    poruke_upisiAlarm(k->pozicija, (const Alarm*)vrednost);
    k->pozicija += ALARM_VELICINA;
}

/* Upisuje u alarm vrednost i vreme merenja koje je izazvalo promenu. */
static void azuriraj(Alarm* alarm, const Merenje* merenje)
{
    alarm->vrednost = merenje->vrednost;
    alarm->vremeMerenja = merenje->vremeMerenja;
}

/* Brise alarm tacke: uklanja ga iz HashMape alarma, pokazivac u tacki postavlja na NULL, pa oslobadja memoriju. */
static void obrisiAlarm(Alarmi* a, Tacka* tacka)
{
    Alarm* alarm = tacka->alarm;
    hm_obrisi(&a->alarmi, alarm->alarmId);
    tacka->alarm = NULL;
    free(alarm);
}

int alarmi_inicijalizuj(Alarmi* a)
{
    if (!hm_inicijalizuj(&a->tacke, BROJ_KORPI)) {
        return 0;
    }
    if (!hm_inicijalizuj(&a->alarmi, BROJ_KORPI)) {
        hm_unisti(&a->tacke, NULL);
        return 0;
    }
    a->sledeciAlarmId = 1;
    a->brojNepoznatihTacaka = 0;
    return 1;
}

int alarmi_ucitajTacke(Alarmi* a, const char* putanja)
{
    return tacke_ucitaj(putanja, &a->tacke);
}

int alarmi_dodajTacku(Alarmi* a, int32_t point, double donja, double gornja, double histerezis)
{
    Tacka* tacka;
    if (!tacke_proveriGranice(donja, gornja, histerezis) || hm_nadji(&a->tacke, point) != NULL) {
        return 0;
    }
    tacka = (Tacka*)malloc(sizeof(Tacka));
    if (tacka == NULL) {
        return 0;
    }
    tacka->point = point;
    tacka->donja = donja;
    tacka->gornja = gornja;
    tacka->histerezis = histerezis;
    tacka->alarm = NULL;
    if (hm_ubaci(&a->tacke, point, tacka) != 1) {
        free(tacka);
        return 0;
    }
    return 1;
}

void alarmi_unisti(Alarmi* a)
{
    hm_unisti(&a->alarmi, free);   
    tacke_oslobodi(&a->tacke);     
}

int alarmi_obradiMerenje(Alarmi* a, const Merenje* merenje, Alarm* promena)
{
    Tacka* tacka = (Tacka*)hm_nadji(&a->tacke, merenje->point);
    Alarm* alarm;
    double v = merenje->vrednost;
    int vanGranica, vracenaUGranice;

    if (tacka == NULL) {
        a->brojNepoznatihTacaka++;
        return 0;
    }

    vanGranica = v > tacka->gornja || v < tacka->donja;
    vracenaUGranice = v < tacka->gornja - tacka->histerezis && v > tacka->donja + tacka->histerezis;
    alarm = tacka->alarm;

    if (alarm == NULL) {
        if (!vanGranica) {
            return 0;
        }
        alarm = (Alarm*)malloc(sizeof(Alarm));
        if (alarm == NULL) {
            printf("[Alarmi] nema memorije za novi alarm\n");
            return 0;
        }
        alarm->alarmId = a->sledeciAlarmId;
        alarm->point = merenje->point;
        alarm->stanje = STANJE_AKTIVAN_NEPOTVRDJEN;
        azuriraj(alarm, merenje);
        if (hm_ubaci(&a->alarmi, alarm->alarmId, alarm) != 1) {
            free(alarm);
            return 0;
        }
        a->sledeciAlarmId++;
        tacka->alarm = alarm;
        *promena = *alarm;
        return PORUKA_NOVI_ALARM;
    }

    switch (alarm->stanje) {
    case STANJE_AKTIVAN_NEPOTVRDJEN:
        if (vracenaUGranice) {
            alarm->stanje = STANJE_NESTAO_NEPOTVRDJEN;
            azuriraj(alarm, merenje);
            *promena = *alarm;
            return PORUKA_PROMENA_STANJA;
        }
        return 0;   

    case STANJE_AKTIVAN_POTVRDJEN:
        if (vracenaUGranice) {
            azuriraj(alarm, merenje);
            *promena = *alarm;
            obrisiAlarm(a, tacka);  
            return PORUKA_BRISANJE_ALARMA;
        }
        return 0;

    case STANJE_NESTAO_NEPOTVRDJEN:
        if (vanGranica) {
            alarm->stanje = STANJE_AKTIVAN_NEPOTVRDJEN;  
            azuriraj(alarm, merenje);
            *promena = *alarm;
            return PORUKA_PROMENA_STANJA;
        }
        return 0;

    default:
        return 0;
    }
}

int alarmi_potvrdi(Alarmi* a, int32_t alarmId, Alarm* promena)
{
    Alarm* alarm = (Alarm*)hm_nadji(&a->alarmi, alarmId);
    Tacka* tacka;

    if (alarm == NULL) {
        return 0;   
    }

    switch (alarm->stanje) {
    case STANJE_AKTIVAN_NEPOTVRDJEN:
        alarm->stanje = STANJE_AKTIVAN_POTVRDJEN;
        *promena = *alarm;
        return PORUKA_PROMENA_STANJA;

    case STANJE_NESTAO_NEPOTVRDJEN:
        *promena = *alarm;
        tacka = (Tacka*)hm_nadji(&a->tacke, alarm->point);
        if (tacka != NULL) {
            obrisiAlarm(a, tacka);   
        }
        return PORUKA_BRISANJE_ALARMA;

    default:
        return 0;  
    }
}

int alarmi_napraviListu(const Alarmi* a, char** podaci, uint32_t* duzina)
{
    uint32_t broj = (uint32_t)hm_broj(&a->alarmi);
    uint32_t velicina = poruke_velicinaListe(broj);
    KontekstListe kontekst;
    char* bafer = (char*)malloc(velicina);

    if (bafer == NULL) {
        printf("[Alarmi] nema memorije za listu alarma\n");
        return 0;
    }
    poruke_upisiU32(bafer, broj);
    kontekst.pozicija = bafer + 4;
    hm_zaSvaki(&a->alarmi, upisiUListu, &kontekst);

    *podaci = bafer;
    *duzina = velicina;
    return 1;
}

int alarmi_brojAlarma(const Alarmi* a)
{
    return hm_broj(&a->alarmi);
}
