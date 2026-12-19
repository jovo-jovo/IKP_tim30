#include "Testovi.h"

int g_brojProvera = 0;
int g_brojPalih = 0;

/* Pokrece sve testove i ispisuje broj provera i palih provera. Vraca 0 ako su svi prosli. */
int main(void)
{
    test_poruke();
    test_mreza();
    test_kruzniBafer();
    test_kruzniBaferNiti();
    test_hashMapa();
    test_lista();
    test_prosirivBafer();
    test_prosirivBaferNiti();
    test_tacke();
    test_alarmi();

    printf("\nProvera: %d, palo: %d\n", g_brojProvera, g_brojPalih);
    printf(g_brojPalih == 0 ? "SVI TESTOVI SU PROSLI\n" : "IMA PALIH TESTOVA\n");
    return g_brojPalih == 0 ? 0 : 1;
}
