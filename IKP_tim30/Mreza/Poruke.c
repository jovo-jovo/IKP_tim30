#include "Poruke.h"
#include "Mreza.h"      

#include <string.h>

void poruke_upisiU32(char* bafer, uint32_t vrednost)
{
    uint32_t mrezno = htonl(vrednost);
    memcpy(bafer, &mrezno, 4);
}

uint32_t poruke_citajU32(const char* bafer)
{
    uint32_t mrezno;
    memcpy(&mrezno, bafer, 4);
    return ntohl(mrezno);
}

void poruke_upisiU64(char* bafer, uint64_t vrednost)
{
    poruke_upisiU32(bafer, (uint32_t)(vrednost >> 32));
    poruke_upisiU32(bafer + 4, (uint32_t)(vrednost & 0xFFFFFFFFu));
}

uint64_t poruke_citajU64(const char* bafer)
{
    uint64_t visa = poruke_citajU32(bafer);
    uint64_t niza = poruke_citajU32(bafer + 4);
    return (visa << 32) | niza;
}

void poruke_upisiDouble(char* bafer, double vrednost)
{
    uint64_t bitovi;
    memcpy(&bitovi, &vrednost, 8);
    poruke_upisiU64(bafer, bitovi);
}

double poruke_citajDouble(const char* bafer)
{
    uint64_t bitovi = poruke_citajU64(bafer);
    double vrednost;
    memcpy(&vrednost, &bitovi, 8);
    return vrednost;
}

void poruke_upisiMerenje(char* bafer, const Merenje* merenje)
{
    poruke_upisiU32(bafer, (uint32_t)merenje->point);
    poruke_upisiDouble(bafer + 4, merenje->vrednost);
    poruke_upisiU64(bafer + 12, (uint64_t)merenje->vremeMerenja);
}

void poruke_citajMerenje(const char* bafer, Merenje* merenje)
{
    merenje->point = (int32_t)poruke_citajU32(bafer);
    merenje->vrednost = poruke_citajDouble(bafer + 4);
    merenje->vremeMerenja = (int64_t)poruke_citajU64(bafer + 12);
}

void poruke_upisiAlarm(char* bafer, const Alarm* alarm)
{
    poruke_upisiU32(bafer, (uint32_t)alarm->alarmId);
    poruke_upisiU32(bafer + 4, (uint32_t)alarm->point);
    poruke_upisiDouble(bafer + 8, alarm->vrednost);
    bafer[16] = (char)alarm->stanje;
    poruke_upisiU64(bafer + 17, (uint64_t)alarm->vremeMerenja);
}

void poruke_citajAlarm(const char* bafer, Alarm* alarm)
{
    alarm->alarmId = (int32_t)poruke_citajU32(bafer);
    alarm->point = (int32_t)poruke_citajU32(bafer + 4);
    alarm->vrednost = poruke_citajDouble(bafer + 8);
    alarm->stanje = (uint8_t)bafer[16];
    alarm->vremeMerenja = (int64_t)poruke_citajU64(bafer + 17);
}

uint32_t poruke_velicinaListe(uint32_t brojAlarma)
{
    return 4u + brojAlarma * ALARM_VELICINA;
}
