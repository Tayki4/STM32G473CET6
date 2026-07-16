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
#define CMD_HEARTBEAT 0x01   // Bağlantı kontrolü ve cihaz durumu
#define CMD_DATA_TX   0x02   // PC'den MCU'ya genel veri gönderimi
#define CMD_DATA_RX   0x03   // MCU'dan PC'ye genel veri alımı

#pragma pack(push, 1)

// Heartbeat / Durum Paketi
typedef struct {
    uint32_t uptime_ms;      // Cihazın çalışma süresi (milisaniye)
    uint8_t  status_flags;   // Hata veya çalışma durum bayrakları
} PayloadHeartbeat;

// Genel Veri Paketi
typedef struct {
    uint16_t data_id;        // Verinin ne olduğunu belirten genel kimlik (örn. sensör ID'si, komut ID'si)
    uint8_t  length;         // Veri uzunluğu
    uint8_t  data[64];       // Maksimum 64 bytelık genel veri alanı
} PayloadGenericData;

#pragma pack(pop)

#endif // PROTOCOL_H
