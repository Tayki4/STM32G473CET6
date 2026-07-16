#include <iostream>
#include <windows.h>
#include <thread>
#include <mutex>
#include <vector>
#include <iomanip>
#include <chrono>
#include <ctime>

// STM32 tarafıyla oluşturduğumuz ortak header'ı PC projemize de dahil ediyoruz:
#include "g473cet6_test/Core/Inc/protocol.h"

class SerialComm {
private:
    HANDLE hSerial;
    bool connected;
    std::thread readThread;

    // Arka Planda Gelen Verileri Yakalayan ve Parse Eden Döngü (State Machine)
    void ReadLoop() {
        DWORD bytesRead;
        uint8_t buffer[1];
        
        ProtocolParserState state = STATE_WAIT_START;
        uint8_t rx_len = 0;
        uint8_t rx_cmd = 0;
        uint8_t rx_payload[255];
        uint8_t rx_payload_idx = 0;
        uint8_t rx_crc = 0;

        while (connected) {
            if (ReadFile(hSerial, buffer, 1, &bytesRead, NULL) && bytesRead > 0) {
                uint8_t b = buffer[0];
                switch (state) {
                    case STATE_WAIT_START:
                        if (b == PROTOCOL_START_BYTE) state = STATE_WAIT_LENGTH;
                        break;
                    case STATE_WAIT_LENGTH:
                        rx_len = b; rx_crc = b; rx_payload_idx = 0;
                        state = STATE_WAIT_CMD;
                        break;
                    case STATE_WAIT_CMD:
                        rx_cmd = b; rx_crc ^= b;
                        state = (rx_len > 0) ? STATE_WAIT_PAYLOAD : STATE_WAIT_CRC;
                        break;
                    case STATE_WAIT_PAYLOAD:
                        rx_payload[rx_payload_idx++] = b; rx_crc ^= b;
                        if (rx_payload_idx >= rx_len) state = STATE_WAIT_CRC;
                        break;
                    case STATE_WAIT_CRC:
                        state = (b == rx_crc) ? STATE_WAIT_STOP : STATE_WAIT_START;
                        break;
                    case STATE_WAIT_STOP:
                        if (b == PROTOCOL_STOP_BYTE) {
                            HandlePacket(rx_cmd, rx_payload, rx_len);
                        }
                        state = STATE_WAIT_START;
                        break;
                }
            }
        }
    }

    // Paket Başarıyla Çözüldüğünde İlgili Etkileşim Tipini Tetikleyen Fonksiyon
    void HandlePacket(uint8_t cmd, uint8_t* payload, uint8_t len) {
        if (cmd == CMD_HEARTBEAT && len == sizeof(PayloadSyncTime)) {
            PayloadSyncTime* pt = (PayloadSyncTime*)payload;
            std::cout << "[MCU] HEARTBEAT | ECU Saati: " 
                      << std::setfill('0') << std::setw(2) << (int)pt->hours << ":" 
                      << std::setfill('0') << std::setw(2) << (int)pt->minutes << ":" 
                      << std::setfill('0') << std::setw(2) << (int)pt->seconds << "\n";
        }
        else if (cmd == CMD_CAN_RX && len == sizeof(PayloadCanFrame)) {
            PayloadCanFrame* pf = (PayloadCanFrame*)payload;
            std::cout << "[MCU] CAN VERISI ALINDI | ID: 0x" << std::hex << pf->can_id << std::dec << " | Data: ";
            for(int i=0; i<8; i++) std::cout << std::hex << (int)pf->data[i] << " ";
            std::cout << std::dec << "\n";
        }
    }

public:
    SerialComm() : hSerial(INVALID_HANDLE_VALUE), connected(false) {}
    ~SerialComm() { Disconnect(); }

    bool Connect(const char* portName) {
        hSerial = CreateFileA(portName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (hSerial == INVALID_HANDLE_VALUE) return false;

        DCB dcbSerialParams = {0};
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
        GetCommState(hSerial, &dcbSerialParams);
        dcbSerialParams.BaudRate = CBR_115200;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity   = NOPARITY;
        SetCommState(hSerial, &dcbSerialParams);

        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = 50;
        timeouts.ReadTotalTimeoutMultiplier = 10;
        SetCommTimeouts(hSerial, &timeouts);

        connected = true;
        readThread = std::thread(&SerialComm::ReadLoop, this);
        return true;
    }

    void Disconnect() {
        if (connected) {
            connected = false;
            if (readThread.joinable()) readThread.join();
            CloseHandle(hSerial);
        }
    }

    // Ortak Frame Oluşturucu Fonksiyon
    void SendPacket(uint8_t cmd, uint8_t* payload, uint8_t len) {
        if (!connected) return;
        std::vector<uint8_t> frame;
        frame.push_back(PROTOCOL_START_BYTE);
        frame.push_back(len);
        frame.push_back(cmd);
        
        uint8_t crc = len ^ cmd;
        for (int i = 0; i < len; i++) {
            frame.push_back(payload[i]);
            crc ^= payload[i];
        }
        
        frame.push_back(crc);
        frame.push_back(PROTOCOL_STOP_BYTE);

        DWORD bytesWritten;
        WriteFile(hSerial, frame.data(), frame.size(), &bytesWritten, NULL);
    }

    /* --------------------------------------------------------
       BOILERPLATE KODLAR (Her Etkileşim Tipi İçin Hazır Şablonlar)
       -------------------------------------------------------- */

    // Etkileşim 2: PC Saatini MCU'ya Yolla
    void SyncTime() {
        std::time_t t = std::time(0);
        std::tm* now = std::localtime(&t);
        
        PayloadSyncTime pt;
        pt.year = now->tm_year % 100;
        pt.month = now->tm_mon + 1;
        pt.day = now->tm_mday;
        pt.hours = now->tm_hour;
        pt.minutes = now->tm_min;
        pt.seconds = now->tm_sec;
        
        SendPacket(CMD_SYNC_TIME, (uint8_t*)&pt, sizeof(pt));
        std::cout << "[PC] -> [MCU] Bilgisayar saati gonderildi.\n";
    }

    // Etkileşim 3: MCU'ya Emir Vererek CAN Hattina Veri Bırak
    void SendCanMessage(uint32_t id, uint8_t* data) {
        PayloadCanFrame pf;
        pf.can_id = id;
        pf.dlc = 8;
        memcpy(pf.data, data, 8);
        
        SendPacket(CMD_CAN_TX, (uint8_t*)&pf, sizeof(pf));
        std::cout << "[PC] -> [MCU] CAN TX Emri Gonderildi (Hedef ID: 0x" << std::hex << id << std::dec << ")\n";
    }
};

int main() {
    SerialComm comm;
    
    std::cout << "Lutfen Baglanilacak COM Portunu Girin (Orn: COM5): ";
    std::string port_str;
    std::cin >> port_str;
    std::string full_port = "\\\\.\\" + port_str;

    if (!comm.Connect(full_port.c_str())) {
        std::cout << "[HATA] " << port_str << " acilamadi!\n";
        return -1;
    }
    std::cout << "[BASARILI] " << port_str << " acildi. Dinleniyor...\n\n";
    
    // (Test) 1. Bağlanır bağlanmaz PC saatini yollayalım:
    comm.SyncTime();

    // (Test) 2. ECU üzerinden dışarıya rastgele bir CAN paketi basmasını isteyelim:
    uint8_t test_data[8] = {0xDE, 0xAD, 0xBE, 0xEF, 1, 2, 3, 4};
    comm.SendCanMessage(0x777, test_data);

    // Uygulamayı açık tut:
    while(true) {
        Sleep(100);
    }
    return 0;
}
