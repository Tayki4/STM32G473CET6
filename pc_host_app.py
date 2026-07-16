import serial
import serial.tools.list_ports
import time
import struct
import threading

PROTOCOL_START_BYTE = 0xAA
PROTOCOL_STOP_BYTE = 0x55
CMD_HEARTBEAT = 0x01
CMD_DATA_TX = 0x02
CMD_DATA_RX = 0x03

class SerialComm:
    def __init__(self):
        self.ser = None
        self.connected = False

    def connect(self):
        ports = list(serial.tools.list_ports.comports())
        if not ports:
            print("[HATA] Sistemde hicbir COM portu bulunamadi!")
            return False

        for p in ports:
            print(f"Deneniyor: {p.device}...")
            try:
                self.ser = serial.Serial(p.device, 115200, timeout=0.05)
                self.connected = True
                print(f"[BASARILI] Otomatik baglanti saglandi: {p.device}\n")
                
                # Okuma thread'ini baslat
                threading.Thread(target=self.read_loop, daemon=True).start()
                return True
            except Exception as e:
                pass
        
        print("[HATA] Bulunan hicbir COM portuna baglanilamadi.")
        return False

    def send_packet(self, cmd, payload):
        if not self.connected: return
        length = len(payload)
        frame = bytearray([PROTOCOL_START_BYTE, length, cmd])
        
        crc = length ^ cmd
        for b in payload:
            frame.append(b)
            crc ^= b
            
        frame.append(crc)
        frame.append(PROTOCOL_STOP_BYTE)
        self.ser.write(frame)

    def send_data(self, data_id, data_bytes):
        # PayloadGenericData struct: uint16 data_id, uint8 length, uint8 data[64]
        # pack "<H B" (Little Endian uint16, uint8)
        length = min(len(data_bytes), 64)
        payload = struct.pack("<HB", data_id, length) + bytes(data_bytes[:length])
        
        # 64 byte'a tamamla (C struct size = 2 + 1 + 64 = 67)
        payload += b'\x00' * (67 - len(payload))
        self.send_packet(CMD_DATA_TX, payload)
        print(f"[PC] -> [MCU] Genel Veri Gonderildi (Hedef ID: 0x{data_id:X})")

    def read_loop(self):
        STATE_START = 0
        STATE_LEN = 1
        STATE_CMD = 2
        STATE_PAYLOAD = 3
        STATE_CRC = 4
        STATE_STOP = 5
        
        state = STATE_START
        rx_len = 0
        rx_cmd = 0
        rx_payload = bytearray()
        rx_crc = 0
        
        while self.connected:
            try:
                b = self.ser.read(1)
                if not b: continue
                b = b[0]
                
                if state == STATE_START:
                    if b == PROTOCOL_START_BYTE:
                        state = STATE_LEN
                elif state == STATE_LEN:
                    rx_len = b
                    rx_crc = b
                    rx_payload = bytearray()
                    state = STATE_CMD
                elif state == STATE_CMD:
                    rx_cmd = b
                    rx_crc ^= b
                    state = STATE_PAYLOAD if rx_len > 0 else STATE_CRC
                elif state == STATE_PAYLOAD:
                    rx_payload.append(b)
                    rx_crc ^= b
                    if len(rx_payload) >= rx_len:
                        state = STATE_CRC
                elif state == STATE_CRC:
                    if b == rx_crc:
                        state = STATE_STOP
                    else:
                        state = STATE_START # CRC Error
                elif state == STATE_STOP:
                    if b == PROTOCOL_STOP_BYTE:
                        self.handle_packet(rx_cmd, rx_payload)
                    state = STATE_START
            except Exception as e:
                print("Baglanti koptu!", e)
                self.connected = False

    def handle_packet(self, cmd, payload):
        if cmd == CMD_HEARTBEAT and len(payload) == 5:
            # PayloadHeartbeat struct: uint32 uptime_ms, uint8 status_flags
            uptime, status = struct.unpack("<IB", payload)
            print(f"[MCU] HEARTBEAT | Uptime: {uptime} ms | Durum: 0x{status:X}")
        elif cmd == CMD_DATA_RX and len(payload) == 67:
            # PayloadGenericData struct: uint16 data_id, uint8 length, uint8 data[64]
            data_id, length = struct.unpack("<HB", payload[:3])
            data = payload[3:3+length]
            hex_data = " ".join(f"{x:02X}" for x in data)
            print(f"[MCU] GENEL VERI ALINDI | ID: 0x{data_id:X} | Veri: {hex_data}")

if __name__ == "__main__":
    comm = SerialComm()
    if comm.connect():
        # Test olarak ID 0x3E9 (1001)'e 4 bytelik veri gonder
        comm.send_data(0x3E9, [0x11, 0x22, 0x33, 0x44])
        
        # Programi acik tut
        while True:
            time.sleep(0.1)
