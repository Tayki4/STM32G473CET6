#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define PROTOCOL_START_BYTE 0xAA
#define PROTOCOL_STOP_BYTE  0x55

/* 
 * Basitleştirilmiş, Genel Amaçlı Komut Seti 
 * Heartbeat, Sync Time ve Get Status birleştirildi.
 * CAN spesifik komutlar genel DATA iletim komutlarına çevrildi.
 */
#define CMD_HEARTBEAT 0x01   // Baglanti kontrolu ve cihaz durumu
#define CMD_DATA_TX   0x02   // PC'den MCU'ya genel veri gonderimi
#define CMD_DATA_RX   0x03   // MCU'dan PC'ye genel veri alimi

/* OTA (Over-The-Air) / Firmware Guncelleme Komutlari */
#define CMD_OTA_START 0x10   // Guncelleme modunu baslatir ve hazirlik yapar
#define CMD_OTA_DATA  0x11   // Firmware (.bin) verisini 64 byte'lik bloklar halinde yollar
#define CMD_OTA_END   0x12   // Guncellemeyi bitirip cihazi yeniden baslatir

#pragma pack(push, 1)

// Heartbeat / Durum Paketi
typedef struct {
    uint32_t uptime_ms;      // Cihazın çalışma süresi (milisaniye)
    uint8_t  status_flags;   // Hata veya çalışma durum bayrakları
} PayloadHeartbeat;

// Genel Veri Paketi
typedef struct {
    uint16_t data_id;        // Verinin ne oldugunu belirten genel kimlik (orn. sensor ID'si, komut ID'si)
    uint8_t  length;         // Veri uzunlugu
    uint8_t  data[64];       // Maksimum 64 bytelik genel veri alani
} PayloadGenericData;

// OTA Veri Paketi
typedef struct {
    uint32_t offset;         // Firmware'in neresine yazilacagi (Flash offset)
    uint8_t  length;         // Bu paketteki veri miktari (Maks 64)
    uint8_t  data[64];       // .bin dosyasindan gelen firmware parcalari
} PayloadOTA;

#pragma pack(pop)

#endif // PROTOCOL_H
