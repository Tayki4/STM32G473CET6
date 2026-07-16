#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

/* Protokol Sabitleri */
#define PROTOCOL_START_BYTE 0xAA
#define PROTOCOL_STOP_BYTE  0x55

/* Etkileşim Türleri (Command IDs) */
typedef enum {
    CMD_HEARTBEAT    = 0x01,
    CMD_SYNC_TIME    = 0x02,
    CMD_CAN_TX       = 0x03,
    CMD_CAN_RX       = 0x04,
    CMD_GET_STATUS   = 0x05,
    CMD_SET_PARAM    = 0x06
} ProtocolCmdID;

/* State Machine (Durum Makinesi) Aşamaları */
typedef enum {
    STATE_WAIT_START = 0,
    STATE_WAIT_LENGTH,
    STATE_WAIT_CMD,
    STATE_WAIT_PAYLOAD,
    STATE_WAIT_CRC,
    STATE_WAIT_STOP
} ProtocolParserState;


/* C/C++ arası memory padding'i önlemek için Pragma Pack kullanıyoruz */
#pragma pack(push, 1)

/* Zaman Senkronizasyonu İçin Veri Yapısı (Payload) */
typedef struct {
    uint8_t year;   // Örn: 26 (2026 için)
    uint8_t month;
    uint8_t day;
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;
} PayloadSyncTime;

/* CAN TX/RX İçin Veri Yapısı (Payload) */
typedef struct {
    uint32_t can_id;
    uint8_t dlc;
    uint8_t data[8];
} PayloadCanFrame;

#pragma pack(pop)

#endif // PROTOCOL_H
