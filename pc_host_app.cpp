#include <iostream>
#include <windows.h>
#include <thread>
#include <vector>
#include <string>
#include <map>
#include <iomanip>
#include <cstring>

// Ortak header
#include "Core/Inc/protocol.h"

class SerialComm {
private:
    HANDLE hSerial;
    bool connected;
    std::thread readThread;

    void ReadLoop() {
        DWORD bytesRead;
        uint8_t buffer[1];
        
        enum ProtocolParserState { STATE_WAIT_START, STATE_WAIT_LENGTH, STATE_WAIT_CMD, STATE_WAIT_PAYLOAD, STATE_WAIT_CRC, STATE_WAIT_STOP };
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

    void HandlePacket(uint8_t cmd, uint8_t* payload, uint8_t len) {
        if (cmd == CMD_HEARTBEAT && len == sizeof(PayloadHeartbeat)) {
            PayloadHeartbeat* hb = (PayloadHeartbeat*)payload;
            std::cout << "[MCU] HEARTBEAT | Uptime: " << hb->uptime_ms << " ms | Durum: 0x" 
                      << std::hex << (int)hb->status_flags << std::dec << "\n";
        }
        else if (cmd == CMD_DATA_RX && len == sizeof(PayloadGenericData)) {
            PayloadGenericData* data = (PayloadGenericData*)payload;
            std::cout << "[MCU] GENEL VERI ALINDI | ID: " << data->data_id << " | Veri: ";
            for(size_t i = 0; i < data->length && i < sizeof(data->data); i++) {
                std::cout << std::hex << (int)data->data[i] << " ";
            }
            std::cout << std::dec << "\n";
        }
    }

public:
    SerialComm() : hSerial(INVALID_HANDLE_VALUE), connected(false) {}
    ~SerialComm() { Disconnect(); }

    bool Connect(const std::string& portName) {
        std::string full_port = "\\\\.\\" + portName;
        hSerial = CreateFileA(full_port.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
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

    // Genel veri gönderme fonksiyonu
    void SendData(uint16_t id, const uint8_t* data, uint8_t length) {
        PayloadGenericData pkt;
        std::memset(&pkt, 0, sizeof(pkt));
        pkt.data_id = id;
        pkt.length = length > sizeof(pkt.data) ? sizeof(pkt.data) : length;
        std::memcpy(pkt.data, data, pkt.length);
        
        SendPacket(CMD_DATA_TX, (uint8_t*)&pkt, sizeof(pkt));
        std::cout << "[PC] -> [MCU] Genel Veri Gonderildi (Hedef ID: " << id << ")\n";
    }
};

// Windows Registry uzerinden COM portlarini otomatik bulma
std::vector<std::string> GetAvailableComPorts() {
    std::vector<std::string> ports;
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD i = 0;
        char valueName[256];
        char data[256];
        DWORD valueNameSize, dataSize, type;

        while (true) {
            valueNameSize = sizeof(valueName);
            dataSize = sizeof(data);
            if (RegEnumValueA(hKey, i, valueName, &valueNameSize, NULL, &type, (LPBYTE)data, &dataSize) == ERROR_SUCCESS) {
                ports.push_back(std::string(data));
                i++;
            } else {
                break;
            }
        }
        RegCloseKey(hKey);
    }
    return ports;
}

int main() {
    SerialComm comm;
    
    std::cout << "Mevcut COM portlari araniyor...\n";
    std::vector<std::string> ports = GetAvailableComPorts();
    
    if (ports.empty()) {
        std::cout << "[HATA] Sistemde hicbir COM portu bulunamadi!\n";
        return -1;
    }

    bool success = false;
    for (const auto& port : ports) {
        std::cout << "Deneniyor: " << port << "...\n";
        if (comm.Connect(port)) {
            std::cout << "[BASARILI] Otomatik baglanti saglandi: " << port << "\n\n";
            success = true;
            break;
        }
    }

    if (!success) {
        std::cout << "[HATA] Bulunan hicbir COM portuna baglanilamadi.\n";
        return -1;
    }
    
    // Test: Herhangi bir veri gonderelim
    uint8_t test_data[] = { 0x11, 0x22, 0x33, 0x44 };
    comm.SendData(1001, test_data, sizeof(test_data));

    while(true) {
        Sleep(100);
    }
    return 0;
}
