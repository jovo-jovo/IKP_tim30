#ifndef LISTA_H
#define LISTA_H

/*
 * Dvostruko spregnuta lista pokazivaca. Nije thread-safe: koristi je jedna nit
 * (na serveru je lista operatera menja samo nit TOZ).
 */

typedef struct CvorListe {
    void* vrednost;
    struct CvorListe* prethodni;
    struct CvorListe* sledeci;
} CvorListe;

typedef struct {
    CvorListe* glava;
    CvorListe* rep;
    int broj;
} Lista;

typedef void (*ListaOslobodi)(void* vrednost);

/*
 * Postavlja praznu listu.
 * lista - lista koja se inicijalizuje
 */
void lista_inicijalizuj(Lista* lista);

/*
 * Dodaje vrednost na kraj liste, O(1).
 * lista    - lista u koju se dodaje
 * vrednost - pokazivac koji se cuva u listi (lista ga ne kopira)
 * Vraca: cvor sa vrednoscu (sluzi za O(1) uklanjanje) ili NULL ako nema memorije.
 */
CvorListe* lista_dodajNaKraj(Lista* lista, void* vrednost);

/*
 * Uklanja cvor iz liste i oslobadja ga, O(1).
 * lista - lista u kojoj je cvor
 * cvor  - cvor koji je vratila lista_dodajNaKraj
 * Vraca: vrednost koja je bila u cvoru (lista je ne oslobadja).
 */
void* lista_ukloni(Lista* lista, CvorListe* cvor);

/*
 * Trazi prvi cvor sa datom vrednoscu (poredi pokazivace), O(n).
 * Vraca: cvor ili NULL ako vrednost nije u listi.
 */
CvorListe* lista_nadji(const Lista* lista, const void* vrednost);

/*
 * Vraca broj elemenata u listi.
 */
int lista_broj(const Lista* lista);

/*
 * Brise sve cvorove liste. Ako oslobodi nije NULL, poziva se za svaku vrednost.
 * lista    - lista koja se prazni; posle poziva je prazna i moze ponovo da se koristi
 * oslobodi - funkcija za oslobadjanje vrednosti ili NULL
 */
void lista_unisti(Lista* lista, ListaOslobodi oslobodi);

#endif
