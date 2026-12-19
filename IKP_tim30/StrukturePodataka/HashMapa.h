#ifndef HASH_MAPA_H
#define HASH_MAPA_H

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

typedef void (*HashMapaPosetilac)(int kljuc, void* vrednost, void* kontekst);

typedef void (*HashMapaOslobodi)(void* vrednost);

int hm_inicijalizuj(HashMapa* mapa, int brojKorpi);

void hm_unisti(HashMapa* mapa, HashMapaOslobodi oslobodi);

int hm_ubaci(HashMapa* mapa, int kljuc, void* vrednost);

void* hm_nadji(const HashMapa* mapa, int kljuc);

void* hm_obrisi(HashMapa* mapa, int kljuc);

int hm_broj(const HashMapa* mapa);

void hm_zaSvaki(const HashMapa* mapa, HashMapaPosetilac posetilac, void* kontekst);

#endif
