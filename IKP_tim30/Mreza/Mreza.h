#ifndef MREZA_H
#define MREZA_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdint.h>

#pragma comment(lib, "Ws2_32.lib")

/*
 * Pokrece WinSock (WSAStartup, verzija 2.2). Poziva se jednom, pre rada sa socket-ima.
 * Vraca: 1 ako je uspelo, 0 ako nije.
 */
int mreza_inicijalizuj(void);

/*
 * Zavrsava rad sa WinSock-om (WSACleanup). Poziva se na kraju, posle zatvaranja svih socket-a.
 */
void mreza_zavrsi(void);

/*
 * Pravi TCP listen socket na datom portu, na svim mreznim karticama.
 * port - port na kome server ceka konekcije
 * Vraca: listen socket ili INVALID_SOCKET ako socket, bind ili listen ne uspe.
 */
SOCKET mreza_napraviListenSocket(uint16_t port);

/*
 * Prihvata jednu konekciju (accept) i iskljucuje Nagle algoritam, da male poruke odmah odu.
 * listenSocket - listen socket sa koga se prihvata
 * Vraca: accepted socket ili INVALID_SOCKET ako accept ne uspe.
 */
SOCKET mreza_prihvati(SOCKET listenSocket);

/*
 * Povezuje se TCP-om na server i iskljucuje Nagle algoritam.
 * adresa - IPv4 adresa servera kao tekst, npr. "127.0.0.1"
 * port   - port servera
 * Vraca: povezan socket ili INVALID_SOCKET ako adresa nije ispravna ili connect ne uspe.
 */
SOCKET mreza_poveziSe(const char* adresa, uint16_t port);

/*
 * Prebacuje socket u neblokirajuci rezim (ioctlsocket FIONBIO).
 * Vraca: 1 ako je uspelo, 0 ako nije.
 */
int mreza_postaviNeblokirajuci(SOCKET s);

/*
 * Zatvara socket (shutdown SD_SEND, pa closesocket) i postavlja ga na INVALID_SOCKET.
 * Ako je socket vec INVALID_SOCKET, ne radi nista.
 * s - adresa socket-a koji se zatvara
 */
void mreza_zatvori(SOCKET* s);

/*
 * Salje tacno duzina bajtova; send se ponavlja dok sve ne ode (send moze poslati manje).
 * Vraca: 1 ako je sve poslato, -1 ako je send vratio gresku.
 */
int mreza_posaljiSve(SOCKET s, const char* bafer, int duzina);

/*
 * Prima tacno duzina bajtova; recv se ponavlja dok sve ne stigne (TCP je tok bajtova).
 * Vraca: 1 ako je sve primljeno, 0 ako je druga strana zatvorila vezu, -1 ako je doslo do greske.
 */
int mreza_primiSve(SOCKET s, char* bafer, int duzina);

/*
 * Salje jednu poruku: zaglavlje [duzina 4 B, mrezni redosled][tip 1 B], pa podaci.
 * s       - socket preko koga se salje
 * tip     - tip poruke (TipPoruke iz Protokol.h)
 * podaci  - podaci poruke (moze NULL ako je duzina 0)
 * duzina  - duzina podataka u bajtovima, najvise MAX_DUZINA_PODATAKA
 * Vraca: 1 ako je poruka poslata, -1 ako nije (greska, preduga poruka ili nema memorije).
 */
int mreza_posaljiPoruku(SOCKET s, uint8_t tip, const char* podaci, uint32_t duzina);

/*
 * Prima jednu celu poruku (zaglavlje, pa tacno onoliko podataka koliko pise u zaglavlju). Blokira.
 * s       - socket sa koga se prima
 * tip     - izlaz: tip poruke
 * podaci  - izlaz: podaci u dinamickoj memoriji (pozivalac ih oslobadja sa free) ili NULL ako ih nema
 * duzina  - izlaz: duzina podataka
 * Vraca: 1 ako je poruka primljena, 0 ako je druga strana zatvorila vezu pre poruke,
 *        -1 ako je doslo do greske ili je zaglavlje neispravno.
 */
int mreza_primiPoruku(SOCKET s, uint8_t* tip, char** podaci, uint32_t* duzina);

#endif
