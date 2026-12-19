#ifndef PORUKE_H
#define PORUKE_H

#include <stdint.h>
#include "Protokol.h"

/*
 * Serijalizacija podataka poruka. Sve visebajtne vrednosti idu u mreznom redosledu (big endian),
 * a pozivalac obezbedjuje da bafer ima dovoljno mesta.
 */

/*
 * Upisuje 32-bitnu vrednost u bafer (4 B, big endian).
 */
void poruke_upisiU32(char* bafer, uint32_t vrednost);

/*
 * Cita 32-bitnu vrednost iz bafera (4 B, big endian).
 */
uint32_t poruke_citajU32(const char* bafer);

/*
 * Upisuje 64-bitnu vrednost u bafer (8 B, big endian).
 */
void poruke_upisiU64(char* bafer, uint64_t vrednost);

/*
 * Cita 64-bitnu vrednost iz bafera (8 B, big endian).
 */
uint64_t poruke_citajU64(const char* bafer);

/*
 * Upisuje double kao 8 bajtova IEEE 754 zapisa u big endian redosledu.
 */
void poruke_upisiDouble(char* bafer, double vrednost);

/*
 * Cita double zapisan sa poruke_upisiDouble.
 */
double poruke_citajDouble(const char* bafer);

/*
 * Upisuje merenje (point, vrednost, vremeMerenja) u bafer od MERENJE_VELICINA bajtova.
 */
void poruke_upisiMerenje(char* bafer, const Merenje* merenje);

/*
 * Cita merenje iz bafera od MERENJE_VELICINA bajtova.
 */
void poruke_citajMerenje(const char* bafer, Merenje* merenje);

/*
 * Upisuje alarm (alarmId, point, vrednost, stanje, vremeMerenja) u bafer od ALARM_VELICINA bajtova.
 */
void poruke_upisiAlarm(char* bafer, const Alarm* alarm);

/*
 * Cita alarm iz bafera od ALARM_VELICINA bajtova.
 */
void poruke_citajAlarm(const char* bafer, Alarm* alarm);

/*
 * Vraca velicinu podataka poruke LISTA_ALARMA: 4 B za broj alarma + brojAlarma * ALARM_VELICINA.
 */
uint32_t poruke_velicinaListe(uint32_t brojAlarma);

#endif
