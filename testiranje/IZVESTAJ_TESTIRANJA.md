# Izveštaj o testiranju — Projekat 30, SCADA alarm server

Datum merenja: 19.12.2026. Svi rezultati (logovi, perfmon CSV, grafikoni) su u `rezultati/`, a skripte
kojima su testovi pokrenuti u `skripte/`.

## 1. Okruženje

| | |
|---|---|
| Računar | Intel Core i5-1334U (10 jezgara, 12 logičkih procesora), 31,6 GB RAM |
| Sistem | Windows 11 Pro |
| Build | Visual Studio 2026 (toolset v145), **Release x64** |
| Raspored | server, RTU-ovi i operateri na **istom računaru** (komunikacija preko loopback-a) |
| Merenje vremena | `QueryPerformanceCounter`: RTU upisuje vreme slanja u `vremeMerenja`, operater računa kašnjenje pri prikazu. QPC je uporediv samo na jednom računaru, zato su svi procesi na istom. |
| Perfmon | `typeperf`, uzorak svake 1 s, brojači u `rezultati/*/brojaci.txt` |

Napomena o mreži: saobraćaj preko loopback-a ne vide brojači `Network Interface`, pa je mrežno
opterećenje mereno brojačem `TCPv4\Segments/sec` (broji i loopback).

## 2. Jedinični testovi struktura podataka i modula

Projekat `Testovi` (`Testovi.exe`): **5217 provera, 0 palih** („SVI TESTOVI SU PROSLI”).

| Struktura / modul | Šta se proverava |
|---|---|
| Poruke | big endian zapis `uint32`, `uint64`, `double`; merenje i alarm |
| Mreža | slanje i prijem poruka preko TCP-a, velika poruka (100.000 B), poruka koja stiže u delovima, zatvaranje veze |
| KruzniBafer | pun/prazan bafer, prelaz preko kraja niza, događaj za kraj; 2 proizvođača i 1 potrošač (40.000 elemenata, redosled i zbir) |
| HashMapa | 5.000 elemenata, duplikat, brisanje, prolazak, kolizije u jednoj korpi |
| Lista | dodavanje, uklanjanje sa početka, iz sredine i sa kraja, pretraga, prolazak u oba smera, 10.000 elemenata |
| ProsirivBafer | rast 2 → 4 → 8 → 10 sa prelazom preko kraja niza, granica rasta, buđenje bez podatka; upisivač i čitalac u posebnim nitima (50.000 elemenata, redosled) |
| Tačke, Alarmi | učitavanje `tacke.txt` (ispravni i neispravni redovi), tabela prelaza alarma, potvrde, lista alarma |

## 3. Test sa malim brojem zahteva

Skripta `skripte/mali_test.py`: 1 RTU, 20 merenja/s, 10 s, 20 % merenja van granica; 2 operatera bez
ispisa, 1 interaktivni operater koji šalje `get`, `ack 1` … `ack 5`, pa `get`, i 1 operater koji se
poveže tek posle testa. Rezultati: `rezultati/mali_test/`.

| Provera | Rezultat |
|---|---|
| Merenja | poslato 200, primljeno 200, obrađeno 200 |
| Isti događaji kod svih operatera | svaki: 39 novih alarma, 17 promena stanja, 3 brisanja |
| Potvrdu jednog vide svi | interaktivni operater je potvrdio 5 alarma; promena stanja posle potvrde stigla je svim operaterima (svi imaju isti broj promena, 17) |
| Alarm koji je nestao i potvrđen briše se | 3 brisanja posle potvrde nestalih alarma |
| Novi operater odmah dobija sve aktivne i nepotvrđene alarme | operater povezan posle testa dobio je listu od 36 alarma, isto koliko ima server |
| Lokalna lista operatera = lista servera | 36 alarma kod svakog operatera i na serveru |
| Kašnjenje merenje → prikaz | prosek 0,27–0,31 ms, najviše 1,07 ms |
| Gašenje | server izašao sa kodom 0, zatvorio vezu operateru koji je ostao povezan |

## 4. Stress test 1: ~10.000 merenja/s iz 50 RTU-ova, 10 operatera

Skripta `skripte/stres_test.py`: 50 RTU-ova šalje ukupno 10.000 merenja/s tokom 60 s, 20 % merenja
van granica (česti prelazi granica), 10 operatera bez ispisa. Rezultati: `rezultati/stres_test/`.

**Obrada:** RTU-ovi su poslali **599.950** merenja (9.997 merenja/s); server je primio i obradio
**599.950**, u baferu merenja na kraju 0. Svaki od 10 operatera dobio je 100 novih alarma i
192.138 promena stanja, isto kao ostali.

**Perfmon po fazama** (pre: server bez klijenata; opterećenje: 50 RTU-ova + 10 operatera; posle: svi
klijenti otišli):

| Brojač | Pre | Opterećenje (min / prosek / max) | Posle |
|---|---|---|---|
| CPU servera (100 % = 1 jezgro) | 0 % | 20 / 103 / 183 % | 0 % |
| CPU celog računara | 22 % | 16 / 29 / 43 % | 15 % |
| Private Bytes servera | 1.684 KB | 2.312 / 2.334 / 2.376 KB | 1.652 KB |
| Working Set servera | 5.376 KB | 6.408 / 6.420 / 6.444 KB | 6.020 KB |
| Handle Count servera | 83 | 183 | 84 |
| Thread Count servera | 7 | 15 / 15,7 / 17 | 5 |
| Context switch-evi/s (ceo sistem) | 11.887 | 39.844 / 42.283 / 47.031 | 7.145 |
| TCP segmenti/s | 30 | 92.515 / 96.072 / 100.508 | 5 |

Niti servera: main, TR, TOP, TOZ i jedna nit TS po operateru (10), uz sistemske niti procesa.
Handle-ova ima 100 više tokom rada: po operateru socket, nit TS i semafor izlaznog bafera (3 × 10),
i socket po RTU-u (50), plus handle-ovi sistema za te veze. Memorija je stabilna tokom celog
opterećenja (bafer merenja se ne puni, izlazni baferi ne rastu), a posle odlaska klijenata vraća se
na početnu vrednost.

Grafikoni (`rezultati/stres_test/grafikoni/`, isprekidane linije su granice faza):
`cpu.svg`, `memorija.svg`, `handle_niti.svg`, `context_switch.svg`, `mreza.svg`.

## 5. Stress test 2: vreme od merenja do prikaza alarma kod 10 operatera

Isto opterećenje kao u stress testu 1. Kašnjenje se meri za svaku poruku koju je izazvalo merenje
(novi alarm, promena stanja, brisanje posle povratka u granice), ukupno 192.238 poruka po operateru.

| Operater | min [ms] | prosek [ms] | max [ms] |
|---|---|---|---|
| 1 | 0,035 | 0,582 | 8,598 |
| 2 | 0,043 | 0,586 | 8,573 |
| 3 | 0,039 | 0,515 | 8,592 |
| 4 | 0,045 | 0,523 | 8,580 |
| 5 | 0,049 | 0,540 | 8,801 |
| 6 | 0,051 | 0,561 | 8,645 |
| 7 | 0,048 | 0,600 | 9,009 |
| 8 | 0,049 | 0,604 | 8,827 |
| 9 | 0,054 | 0,608 | 8,793 |
| 10 | 0,051 | 0,609 | 8,784 |
| **Ukupno** | **0,035** | **0,573** | **9,009** |

Prosečno kašnjenje je ispod 1 ms. Najveće vrednosti (~9 ms) su pojedinačni slučajevi kada sistem
preključi nit (na istom računaru rade i 50 RTU niti i 10 operatera).

## 6. Spor operater

Skripta `skripte/spor_operater.py`: jedan „operater” pošalje Connect() i više ništa ne čita (mali
prijemni bafer), uz normalnog operatera i 50 RTU-ova (10.000 merenja/s, 40 % van granica, 6 s).
Rezultati: `rezultati/spor_operater/`.

- `send` ka sporom operateru istekne (timeout 2 s), a kada njegov izlazni bafer dostigne 10.000 poruka,
  server ga izbacuje: „operater 1 je spor (izlazni bafer pun), izbacuje se”.
- Obrada merenja i drugi operater rade normalno: obrađeno svih 59.958 merenja, drugi operater ima
  prosečno kašnjenje 0,44 ms.

## 7. Curenje resursa i uredno gašenje

### Perfmon kroz ponovljene cikluse
Skripta `skripte/ciklusi.py`: jedan server, tri ciklusa (10 operatera + 50 RTU-ova 5 s, pa svi odu).
Rezultati: `rezultati/ciklusi/`.

| Trenutak | Handle Count | Thread Count | Private Bytes |
|---|---|---|---|
| Posle starta servera | 83 | 7 | 1.672 KB |
| Posle 1. ciklusa | 84 | 7 | 1.700 KB |
| Posle 2. ciklusa | 84 | 5 | 1.656 KB |
| Posle 3. ciklusa | 84 | 5 | 1.656 KB |

Handle-ovi, niti i memorija ne rastu iz ciklusa u ciklus: **nema curenja**. Jedan handle više posle
prvog ciklusa je jednokratna inicijalizacija sistema (WinSock) i ne ponavlja se. Broj niti padne
ispod početnog jer sistem gasi svoje pomoćne niti iz thread pool-a.

### UMDH
Skripta `skripte/umdh.ps1` (pokreće se kao administrator, uz Debugging Tools for Windows; sa
`-AutoGasenje` sama ugasi server): uključi `gflags +ust` za `Server.exe`, snimi heap servera posle
starta, posle 1. i posle 2. ciklusa opterećenja (10 operatera + 50 RTU-ova, 10.000 merenja/s, 20 s),
pa uporedi snimke. Rezultati: `rezultati/umdh/`.

| Poređenje | Razlika u heap-u | Razlika u broju alokacija |
|---|---|---|
| snimak 1 (posle starta) → snimak 2 (posle 1. ciklusa) | +7.144 B | +219 |
| snimak 2 (posle 1. ciklusa) → snimak 3 (posle 2. ciklusa) | **0 B** | **0** |

Posle drugog, istog ciklusa heap je potpuno isti kao posle prvog: ponovljeno povezivanje i odjava
10 operatera i 50 RTU-ova i obrada 200.000 merenja **ne ostavljaju nijednu alokaciju**, pa memorija ne
curi. Porast posle prvog ciklusa je jednokratan i ne ponavlja se, kao i jedan handle više u perfmon
merenju; najverovatnije su to alokacije sistemskih biblioteka pri prvoj upotrebi (WinSock, thread
pool). UMDH je sve alokacije prijavio pod `BackTrace0` (bez razloženog stack trace-a), pa izvor tih
7 KB nije moguće tačno pokazati; zbirovi i poređenje snimaka su ispravni. U ovom testu server je
obradio svih 399.929 merenja i uredno se ugasio.

### Uredno gašenje
U svim testovima server se ugasio tasterom q sa izlaznim kodom 0:
- TR i TOP izlaze iz `select` petlje (događaj za kraj), TOP upiše ODJAVA za sve operatere;
- TOZ obradi sve odjave (svaka TS nit se probudi i sama završi), pa izađe;
- main sačeka sve niti, zatvori sockete i handle-ove i oslobodi bafere, mape i alarme.

Nijedna nit se ne prekida nasilno (nema `TerminateThread`).

## 8. Kako ponoviti

Iz foldera `IKP_tim30` posle Release x64 build-a, u PowerShell-u (treba Python 3):

```powershell
python ..\testiranje\skripte\mali_test.py x64\Release Server ..\testiranje\rezultati\mali_test 1 20 10 2
python ..\testiranje\skripte\stres_test.py x64\Release Server ..\testiranje\rezultati\stres_test 60 10000 50 10
python ..\testiranje\skripte\spor_operater.py x64\Release Server ..\testiranje\rezultati\spor_operater
python ..\testiranje\skripte\ciklusi.py x64\Release Server ..\testiranje\rezultati\ciklusi 3
python ..\testiranje\skripte\grafikoni.py ..\testiranje\rezultati\stres_test\perfmon.csv ..\testiranje\rezultati\stres_test\faze.txt ..\testiranje\rezultati\stres_test\grafikoni
```

Skripte same pokreću server u posebnom prozoru i na kraju ga gase tasterom q.

UMDH (PowerShell pokrenut kao administrator):

```powershell
powershell -ExecutionPolicy Bypass -File ..\testiranje\skripte\umdh.ps1 -AutoGasenje
```
