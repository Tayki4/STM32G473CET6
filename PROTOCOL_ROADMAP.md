# PC - MCU (STM32G4) Genel Haberleşme Protokolü ve Yol Haritası

Bu doküman, STM32G473CET6 mikrodenetleyicisi (ECU) ile bilgisayar (PC Host) arasındaki USB CDC (Seri Port) tabanlı genel haberleşme mimarisini tanımlar. Önceki karmaşık protokol sadeleştirilmiş ve tamamen esnek, veri odaklı (Generic) bir yapıya geçilmiştir.

## 1. Etkileşim Türleri (Interaction Types)

| CMD_ID | İsim            | Yön       | Açıklama                                                                                                                                               |
| ------ | --------------- | --------- | ------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `0x01` | `CMD_HEARTBEAT` | MCU -> PC | Periyodik olarak MCU'nun çalıştığını, uptime süresini ve anlık hata/durum bayraklarını bildirir.                                                       |
| `0x02` | `CMD_DATA_TX`   | PC -> MCU | PC'den MCU'ya gönderilen genel veri paketi. Paketin içindeki "Data ID" sayesinde CAN hattına yönlendirilebilir veya saat verisi olarak kullanılabilir. |
| `0x03` | `CMD_DATA_RX`   | MCU -> PC | MCU'dan PC'ye gönderilen genel veri paketi. CAN hattından gelen herhangi bir veri ID bazlı olarak doğrudan PC'ye iletilir.                             |
| `0x10` | `CMD_OTA_START` | PC -> MCU | (YENI) Cihazi bootloader veya guncelleme moduna sokar. Flash hafizayi silip hazirlik yapar.                                                            |
| `0x11` | `CMD_OTA_DATA`  | PC -> MCU | (YENI) Firmware (.bin) dosyasinin parcalarini (64 Byte bloklar) gonderir.                                                                              |
| `0x12` | `CMD_OTA_END`   | PC -> MCU | (YENI) Guncellemenin bittigini bildirir, MCU yeniden baslar (Soft Reset) ve yeni koda gecer.                                                           |

## 2. Genel Paket Yapısı (Frame Structure)

Haberleşmede rastgele karakter kayıplarını ve karışıklıkları önlemek için her iki taraf da aşağıdaki durum makinesi (State Machine) uyumlu dizilimi kullanır:

`[START_BYTE] [LENGTH] [CMD_ID] [PAYLOAD...] [CRC] [STOP_BYTE]`

* **START_BYTE (1 Byte):** `0xAA`
* **LENGTH (1 Byte):** Payload dizisinin bayt cinsinden uzunluğu.
* **CMD_ID (1 Byte):** Yukarıdaki tablodan alınacak komut kimliği.
* **PAYLOAD:** Alt paket yapısı (`PayloadHeartbeat` veya `PayloadGenericData`).
* **CRC (1 Byte):** Basit XOR Checksum (LENGTH, CMD_ID ve PAYLOAD baytlarının XOR toplamı).
* **STOP_BYTE (1 Byte):** `0x55`

### Payload Tipleri

**PayloadHeartbeat (Uptime ve Durum):**

* `uptime_ms` (4 Byte - `uint32_t`): MCU'nun çalıştığı süre.
* `status_flags` (1 Byte - `uint8_t`): Donanım durum bayrağı.

**PayloadGenericData (Genel Veri):**

* `data_id` (2 Byte - `uint16_t`): Verinin kimliği (örn: CAN mesajı ID'si veya komut parametresi).
* `length` (1 Byte - `uint8_t`): İçerdiği verinin uzunluğu (Maks. 64).
* `data` (64 Byte): Asıl veri dizisi.

## 3. Güncel Yol Haritası (Roadmap) ve Durum

### Aşama 1: Ortak Tanımlamalar (`protocol.h`) - [TAMAMLANDI]

* Hem C (STM32) hem de C++ (PC) projeleri için ortak `protocol.h` dosyası oluşturuldu.
* `#pragma pack(push, 1)` ile bellek hizalaması (alignment padding) önlendi.

### Aşama 2: STM32 Entegrasyonu (C) -

* **ECU Kurallarına Sadakat:** Veri işleme operasyonları ana döngüde (`while(1)`) bayraklarla değil, doğrudan `CDC_Receive_FS` kesmesi içerisinde State Machine (Durum Makinesi) ile çözüldü.
* `HAL_GetTick()` iptal edildi. Donanım timer'ı (TIM4) içerisinde özel bir sayaç kurularak SysTick bağımlılığı kaldırıldı.
* Düz metin (String) üzerinden iletişim tamamen terk edilerek Binary (Byte) paketi sistemine geçildi.

### Aşama 3: PC Host Yazılımı (C++) - 

* Dinamik olarak aktif COM portlarını bulan Windows Registry fonksiyonu eklendi (`HARDWARE\DEVICEMAP\SERIALCOMM`).
* Yeni protokol türlerine uygun C++ Serial Port sınıfı oluşturuldu. `memcpy` gibi standart kütüphanelerle donanım seviyesi bellek kopyalama sağlandı.

### Aşama 4: Hataların Giderilmesi ve Test - 

* STM32 kodunun derleme aşamasında çıkan donanımsal çakışma ve kütüphane hataları giderilecek.
* CubeMX üzerinden HAL -> LL dönüşümleri tamamlanarak sistem donanım seviyesinde koşturulacak.
