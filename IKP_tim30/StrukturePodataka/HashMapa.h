#ifndef HASH_MAPA_H
#define HASH_MAPA_H

/*
 * Hash mapa sa celobrojnim kljucem i pokazivacem kao vrednoscu. Kolizije se resavaju
 * ulancavanjem (lista po korpi). Prosecno O(1) za ubacivanje, pretragu i brisanje.
 * Nije thread-safe: na serveru je koristi samo nit TOZ (HashMapa tacaka i HashMapa alarma).
 */

typedef struct CvorHashMape {
    int kljuc;
    void* vrednost;
    struct CvorHashMape* sledeci;
} CvorHashMape;

typedef struct {
    CvorHashMape** korpe;
    int brojKorpi;
    int brojElemenata;
} HashMapa;

/* Funkcija koja se poziva za svaki element u hm_zaSvaki. */
typedef void (*HashMapaPosetilac)(int kljuc, void* vrednost, void* kontekst);

/* Funkcija koja oslobadja vrednost u hm_unisti. */
typedef void (*HashMapaOslobodi)(void* vrednost);

/*
 * Pravi praznu mapu.
 * mapa      - mapa koja se inicijalizuje
 * brojKorpi - broj korpi (lista) u tabeli
 * Vraca: 1 ako je uspelo, 0 ako je brojKorpi neispravan ili nema memorije.
 */
int hm_inicijalizuj(HashMapa* mapa, int brojKorpi);

/*
 * Brise sve cvorove i tabelu korpi. Ako oslobodi nije NULL, poziva se za svaku vrednost.
 */
void hm_unisti(HashMapa* mapa, HashMapaOslobodi oslobodi);

/*
 * Ubacuje par kljuc-vrednost. Mapa cuva pokazivac, ne kopira vrednost.
 * Vraca: 1 ako je ubaceno, 0 ako kljuc vec postoji (mapa se ne menja),
 *        -1 ako je vrednost NULL ili nema memorije.
 */
int hm_ubaci(HashMapa* mapa, int kljuc, void* vrednost);

/*
 * Trazi vrednost po kljucu.
 * Vraca: vrednost ili NULL ako kljuc ne postoji.
 */
void* hm_nadji(const HashMapa* mapa, int kljuc);

/*
 * Uklanja kljuc iz mape. Vrednost se ne oslobadja.
 * Vraca: vrednost koja je bila uz kljuc ili NULL ako kljuc ne postoji.
 */
void* hm_obrisi(HashMapa* mapa, int kljuc);

/*
 * Vraca broj elemenata u mapi.
 */
int hm_broj(const HashMapa* mapa);

/*
 * Poziva posetioca za svaki element mape (redosled nije odredjen). Posetilac ne sme da menja mapu.
 * kontekst - podatak koji se prosledjuje posetiocu
 */
void hm_zaSvaki(const HashMapa* mapa, HashMapaPosetilac posetilac, void* kontekst);

#endif
