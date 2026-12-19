#include "Testovi.h"
#include "Alarmi.h"
#include "Tacke.h"
#include "Poruke.h"

#include <stdlib.h>

#define TEST_FAJL "test_tacke.txt"

/* Pravi merenje sa rastucim vremenom merenja. */
static Merenje merenje(int32_t point, double vrednost)
{
    static int64_t vreme = 0;
    Merenje m;
    m.point = point;
    m.vrednost = vrednost;
    m.vremeMerenja = ++vreme;
    return m;
}

/* Upisuje tekst u privremeni fajl tacaka. Vraca 1 ako je uspelo. */
static int napisiFajl(const char* tekst)
{
    FILE* f = NULL;
    if (fopen_s(&f, TEST_FAJL, "w") != 0 || f == NULL) {
        return 0;
    }
    fputs(tekst, f);
    fclose(f);
    return 1;
}

/* Upisuje tekst u fajl i ucitava ga sa tacke_ucitaj. Vraca rezultat ucitavanja (-2 ako fajl nije napravljen). */
static int ucitajTestFajl(const char* tekst)
{
    HashMapa tacke;
    int rezultat;
    if (!napisiFajl(tekst) || !hm_inicijalizuj(&tacke, 16)) {
        return -2;
    }
    rezultat = tacke_ucitaj(TEST_FAJL, &tacke);
    tacke_oslobodi(&tacke);
    remove(TEST_FAJL);
    return rezultat;
}

void test_tacke(void)
{
    printf("Tacke: provera granica i ucitavanje fajla\n");

    PROVERI(tacke_proveriGranice(0, 100, 5) == 1);
    PROVERI(tacke_proveriGranice(0, 100, 0) == 1);
    PROVERI(tacke_proveriGranice(0, 100, 50) == 0);
    PROVERI(tacke_proveriGranice(0, 100, 60) == 0);
    PROVERI(tacke_proveriGranice(0, 100, -1) == 0);
    PROVERI(tacke_proveriGranice(10, 5, 0) == 0);

    PROVERI(ucitajTestFajl("# komentar\n\n1 0 100 5\n2 -50 50 2.5\n") == 2);
    PROVERI(ucitajTestFajl("1 0 100 50\n") == -1);
    PROVERI(ucitajTestFajl("1 0 100 5\n1 0 100 5\n") == -1);
    PROVERI(ucitajTestFajl("1 0 100\n") == -1);
    PROVERI(ucitajTestFajl("1 0 100 5 x\n") == -1);
    PROVERI(ucitajTestFajl("# samo komentar\n") == -1);
    PROVERI(tacke_ucitaj("ne_postoji.txt", NULL) == -1);
}

void test_alarmi(void)
{
    Alarmi a;
    Alarm p;
    Merenje m;
    char* lista = NULL;
    uint32_t duzina = 0;

    printf("Alarmi: tabela prelaza\n");

    PROVERI(alarmi_inicijalizuj(&a) == 1);
    PROVERI(alarmi_dodajTacku(&a, 1, 0, 100, 10) == 1);
    PROVERI(alarmi_dodajTacku(&a, 1, 0, 100, 10) == 0);
    PROVERI(alarmi_dodajTacku(&a, 2, 0, 100, 50) == 0);
    PROVERI(alarmi_dodajTacku(&a, 2, -50, 50, 5) == 1);

    m = merenje(99, 1000);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    PROVERI(a.brojNepoznatihTacaka == 1);

    m = merenje(1, 50);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    m = merenje(1, 100);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    m = merenje(1, 0);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    PROVERI(alarmi_brojAlarma(&a) == 0);

    m = merenje(1, 101);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_NOVI_ALARM);
    PROVERI(p.alarmId == 1 && p.point == 1 && p.stanje == STANJE_AKTIVAN_NEPOTVRDJEN);
    PROVERI(p.vrednost == 101 && p.vremeMerenja == m.vremeMerenja);
    PROVERI(alarmi_brojAlarma(&a) == 1);

    m = merenje(1, 130);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    m = merenje(1, -20);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    PROVERI(alarmi_brojAlarma(&a) == 1);

    m = merenje(1, 90);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    m = merenje(1, 5);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);

    m = merenje(1, 89);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_PROMENA_STANJA);
    PROVERI(p.alarmId == 1 && p.stanje == STANJE_NESTAO_NEPOTVRDJEN && p.vrednost == 89);

    m = merenje(1, 50);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);

    m = merenje(1, 150);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_PROMENA_STANJA);
    PROVERI(p.alarmId == 1 && p.stanje == STANJE_AKTIVAN_NEPOTVRDJEN && p.vrednost == 150);
    PROVERI(alarmi_brojAlarma(&a) == 1);

    PROVERI(alarmi_potvrdi(&a, 1, &p) == PORUKA_PROMENA_STANJA);
    PROVERI(p.alarmId == 1 && p.stanje == STANJE_AKTIVAN_POTVRDJEN);
    PROVERI(alarmi_potvrdi(&a, 1, &p) == 0);
    PROVERI(alarmi_potvrdi(&a, 999, &p) == 0);

    m = merenje(1, 120);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);
    m = merenje(1, 95);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == 0);

    m = merenje(1, 50);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_BRISANJE_ALARMA);
    PROVERI(p.alarmId == 1);
    PROVERI(alarmi_brojAlarma(&a) == 0);
    PROVERI(((Tacka*)hm_nadji(&a.tacke, 1))->alarm == NULL);
    PROVERI(alarmi_potvrdi(&a, 1, &p) == 0);

    m = merenje(1, -1);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_NOVI_ALARM);
    PROVERI(p.alarmId == 2 && p.stanje == STANJE_AKTIVAN_NEPOTVRDJEN);

    m = merenje(1, 11);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_PROMENA_STANJA);
    PROVERI(p.stanje == STANJE_NESTAO_NEPOTVRDJEN);
    PROVERI(alarmi_potvrdi(&a, 2, &p) == PORUKA_BRISANJE_ALARMA);
    PROVERI(p.alarmId == 2);
    PROVERI(alarmi_brojAlarma(&a) == 0);
    PROVERI(((Tacka*)hm_nadji(&a.tacke, 1))->alarm == NULL);

    printf("Alarmi: lista alarma\n");

    PROVERI(alarmi_napraviListu(&a, &lista, &duzina) == 1);
    PROVERI(duzina == 4 && poruke_citajU32(lista) == 0);
    free(lista);

    m = merenje(1, 200);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_NOVI_ALARM);
    m = merenje(2, 60);
    PROVERI(alarmi_obradiMerenje(&a, &m, &p) == PORUKA_NOVI_ALARM);
    PROVERI(alarmi_potvrdi(&a, 4, &p) == PORUKA_PROMENA_STANJA);
    PROVERI(alarmi_napraviListu(&a, &lista, &duzina) == 1);
    PROVERI(duzina == poruke_velicinaListe(2) && poruke_citajU32(lista) == 2);
    if (lista != NULL && duzina == poruke_velicinaListe(2)) {
        Alarm x, y;
        poruke_citajAlarm(lista + 4, &x);
        poruke_citajAlarm(lista + 4 + ALARM_VELICINA, &y);
        if (x.alarmId == 4) {
            Alarm t = x;
            x = y;
            y = t;
        }
        PROVERI(x.alarmId == 3 && x.point == 1 && x.stanje == STANJE_AKTIVAN_NEPOTVRDJEN && x.vrednost == 200);
        PROVERI(y.alarmId == 4 && y.point == 2 && y.stanje == STANJE_AKTIVAN_POTVRDJEN && y.vrednost == 60);
    }
    free(lista);

    alarmi_unisti(&a);
}
