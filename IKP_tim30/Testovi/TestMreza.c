#include "Testovi.h"
#include "Mreza.h"
#include "Poruke.h"
#include "Protokol.h"

#include <stdlib.h>
#include <string.h>

#define TEST_PORT 27099

void test_poruke(void)
{
    char b[64];
    Merenje m1, m2;
    Alarm a1, a2;

    printf("Poruke: redosled bajtova i zapisi\n");

    poruke_upisiU32(b, 0x01020304u);
    PROVERI(b[0] == 0x01 && b[1] == 0x02 && b[2] == 0x03 && b[3] == 0x04);
    PROVERI(poruke_citajU32(b) == 0x01020304u);
    poruke_upisiU32(b, 0xFFFFFFFFu);
    PROVERI(poruke_citajU32(b) == 0xFFFFFFFFu);

    poruke_upisiU64(b, 0x0102030405060708ull);
    PROVERI(b[0] == 0x01 && b[7] == 0x08);
    PROVERI(poruke_citajU64(b) == 0x0102030405060708ull);

    poruke_upisiDouble(b, 3.14159);
    PROVERI(poruke_citajDouble(b) == 3.14159);
    poruke_upisiDouble(b, -0.1);
    PROVERI(poruke_citajDouble(b) == -0.1);
    poruke_upisiDouble(b, 0.0);
    PROVERI(poruke_citajDouble(b) == 0.0);
    poruke_upisiDouble(b, 1.0);
    PROVERI((unsigned char)b[0] == 0x3F && (unsigned char)b[1] == 0xF0 && b[7] == 0);

    m1.point = 42;
    m1.vrednost = -17.25;
    m1.vremeMerenja = 123456789012345ll;
    poruke_upisiMerenje(b, &m1);
    poruke_citajMerenje(b, &m2);
    PROVERI(m2.point == 42 && m2.vrednost == -17.25 && m2.vremeMerenja == 123456789012345ll);

    a1.alarmId = 7;
    a1.point = -3;
    a1.vrednost = 101.5;
    a1.stanje = STANJE_NESTAO_NEPOTVRDJEN;
    a1.vremeMerenja = 987654321ll;
    poruke_upisiAlarm(b, &a1);
    poruke_citajAlarm(b, &a2);
    PROVERI(a2.alarmId == 7 && a2.point == -3 && a2.vrednost == 101.5);
    PROVERI(a2.stanje == STANJE_NESTAO_NEPOTVRDJEN && a2.vremeMerenja == 987654321ll);

    PROVERI(poruke_velicinaListe(0) == 4);
    PROVERI(poruke_velicinaListe(2) == 4 + 2 * ALARM_VELICINA);
}

void test_mreza(void)
{
    SOCKET listenSocket, klijent, server;
    char podaci[MERENJE_VELICINA];
    char* primljeno = NULL;
    uint8_t tip = 0;
    uint32_t duzina = 0;
    Merenje m1, m2;
    char* veliki;
    uint32_t i;
    char deo[ZAGLAVLJE_VELICINA + ACKNOWLEDGE_VELICINA];

    printf("Mreza: slanje i prijem poruka\n");

    PROVERI(mreza_inicijalizuj() == 1);
    listenSocket = mreza_napraviListenSocket(TEST_PORT);
    PROVERI(listenSocket != INVALID_SOCKET);
    if (listenSocket == INVALID_SOCKET) {
        mreza_zavrsi();
        return;
    }
    klijent = mreza_poveziSe("127.0.0.1", TEST_PORT);
    PROVERI(klijent != INVALID_SOCKET);
    server = mreza_prihvati(listenSocket);
    PROVERI(server != INVALID_SOCKET);
    if (klijent == INVALID_SOCKET || server == INVALID_SOCKET) {
        mreza_zatvori(&klijent);
        mreza_zatvori(&server);
        mreza_zatvori(&listenSocket);
        mreza_zavrsi();
        return;
    }

    m1.point = 5;
    m1.vrednost = 12.5;
    m1.vremeMerenja = 1000;
    poruke_upisiMerenje(podaci, &m1);
    PROVERI(mreza_posaljiPoruku(klijent, PORUKA_MERENJE, podaci, MERENJE_VELICINA) == 1);
    PROVERI(mreza_primiPoruku(server, &tip, &primljeno, &duzina) == 1);
    PROVERI(tip == PORUKA_MERENJE && duzina == MERENJE_VELICINA && primljeno != NULL);
    if (primljeno != NULL) {
        poruke_citajMerenje(primljeno, &m2);
        PROVERI(m2.point == 5 && m2.vrednost == 12.5 && m2.vremeMerenja == 1000);
        free(primljeno);
        primljeno = NULL;
    }

    PROVERI(mreza_posaljiPoruku(klijent, PORUKA_CONNECT, NULL, 0) == 1);
    PROVERI(mreza_primiPoruku(server, &tip, &primljeno, &duzina) == 1);
    PROVERI(tip == PORUKA_CONNECT && duzina == 0 && primljeno == NULL);

    veliki = (char*)malloc(100000);
    if (veliki != NULL) {
        for (i = 0; i < 100000; i++) {
            veliki[i] = (char)(i % 251);
        }
        PROVERI(mreza_posaljiPoruku(server, PORUKA_LISTA_ALARMA, veliki, 100000) == 1);
        PROVERI(mreza_primiPoruku(klijent, &tip, &primljeno, &duzina) == 1);
        PROVERI(tip == PORUKA_LISTA_ALARMA && duzina == 100000);
        PROVERI(primljeno != NULL && memcmp(primljeno, veliki, 100000) == 0);
        free(primljeno);
        primljeno = NULL;
        free(veliki);
    }

    poruke_upisiU32(deo, ACKNOWLEDGE_VELICINA);
    deo[4] = (char)PORUKA_ACKNOWLEDGE;
    poruke_upisiU32(deo + ZAGLAVLJE_VELICINA, 77);
    PROVERI(mreza_posaljiSve(klijent, deo, 2) == 1);
    Sleep(50);
    PROVERI(mreza_posaljiSve(klijent, deo + 2, (int)sizeof(deo) - 2) == 1);
    PROVERI(mreza_primiPoruku(server, &tip, &primljeno, &duzina) == 1);
    PROVERI(tip == PORUKA_ACKNOWLEDGE && duzina == ACKNOWLEDGE_VELICINA);
    if (primljeno != NULL) {
        PROVERI(poruke_citajU32(primljeno) == 77);
        free(primljeno);
        primljeno = NULL;
    }

    PROVERI(mreza_postaviNeblokirajuci(klijent) == 1);
    PROVERI(recv(klijent, deo, 1, 0) == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK);

    mreza_zatvori(&klijent);
    PROVERI(klijent == INVALID_SOCKET);
    PROVERI(mreza_primiPoruku(server, &tip, &primljeno, &duzina) == 0);

    mreza_zatvori(&server);
    mreza_zatvori(&listenSocket);
    mreza_zavrsi();
}
