# STM32G4 USB to CAN Bridge & Host Application

This repository contains the firmware (STM32G473) and the PC host application (C++) for a USB CDC to CAN bus bridge. It establishes a robust, frame-based serial communication protocol between the PC and the ECU, allowing real-time CAN bus monitoring, message transmission, and RTC time synchronization.

## Features
* **Custom Frame Protocol:** Implements a state-machine-driven parser (`START` -> `LENGTH` -> `CMD` -> `PAYLOAD` -> `CRC` -> `STOP`) ensuring data integrity over USB CDC.
* **CAN RX/TX Routing:** Direct forwarding of CAN frames from the vehicle/bus to the PC, and vice-versa.
* **Time Synchronization:** PC host can synchronize the STM32's hardware RTC module on connection.
* **Heartbeat Mechanism:** MCU periodically broadcasts its status to ensure link safety.

## Architecture
The system consists of two main parts:
1. **STM32 Firmware:** Developed using STM32CubeMX and HAL libraries. The USB CDC receive interrupts are tied directly to a state-machine parser to process frames instantly without polling delays.
2. **PC Host (C++):** A multi-threaded Windows application utilizing the Win32 API for serial port access. It parses incoming telemetry and provides boilerplate functions to dispatch commands (like `CMD_CAN_TX` or `CMD_SYNC_TIME`) to the MCU.

---

# STM32G4 USB - CAN Köprüsü ve Host Uygulaması

Bu depo, PC ile ECU (STM32G473) arasında USB CDC (Sanal Seri Port) üzerinden haberleşmeyi sağlayan, çerçeve (frame) tabanlı özel bir iletişim protokolü ve C++ host uygulamasını içerir. Temel amacı CAN hattını canlı olarak dinlemek, PC üzerinden CAN hattına veri basmak ve donanımsal senkronizasyonları (RTC vb.) sağlamaktır.

## Özellikler
* **Özel Paket Protokolü:** USB üzerinden oluşabilecek veri kayıplarını engellemek için `BAŞLANGIÇ` -> `UZUNLUK` -> `KOMUT` -> `VERİ` -> `CRC` -> `BİTİŞ` aşamalarından oluşan durum makinesi (state-machine) tabanlı bir ayrıştırıcı kullanır.
* **CAN RX/TX Yönlendirmesi:** Araçtan veya test ortamından gelen CAN mesajlarını anında PC'ye aktarır; PC'den gelen komutları doğrudan CAN hattına yazar.
* **Zaman Senkronizasyonu:** Bağlantı kurulduğunda PC'nin sistem saatini STM32'nin donanımsal RTC modülüne eşitler.
* **Heartbeat (Kalp Atışı):** Mikrodenetleyici periyodik olarak canlı olduğunu ve anlık durumunu PC'ye bildirir.

## Mimari
Sistem iki ana bileşenden oluşur:
1. **STM32 Gömülü Yazılımı:** STM32CubeMX ve HAL kütüphaneleriyle geliştirilmiştir. Gelen veriler ana döngüyü (while) beklemeden, doğrudan USB kesmesi (interrupt) içinde çalışan durum makinesi ile işlenir.
2. **PC Host (C++):** Win32 API kullanılarak yazılmış çok iş parçacıklı (multi-threaded) bir Windows uygulamasıdır. Gelen telemetriyi yakalar ve mikrodenetleyiciye komut göndermek için (örneğin CAN mesajı yollamak) hazır şablon fonksiyonlar sunar.
