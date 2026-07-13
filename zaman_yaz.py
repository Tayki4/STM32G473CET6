import serial
import time
from datetime import datetime

# COM port numarasını kendi bilgisayarına göre güncelle
PORT = 'COM5' 
BAUD_RATE = 115200 

try:
    ser = serial.Serial(PORT, BAUD_RATE, timeout=1)
    print(f"{PORT} portuna bağlanıldı.")
    
    # Şu anki zamanı al ve formata dönüştür: "TIME:YYMMDDHHMMSS"
    now = datetime.now()
    time_str = now.strftime("TIME:%y%m%d%H%M%S")
    
    print(f"Gönderilen veri: {time_str}")
    
    # Veriyi gönder
    ser.write((time_str).encode('utf-8'))
    
    # Cihazdan gelen yanıtı bekle
    time.sleep(0.5)
    if ser.in_waiting > 0:
        response = ser.readline().decode('utf-8').strip()
        print(f"Cihazdan Gelen Yanıt: {response}")

except serial.SerialException as e:
    print(f"Port hatası: {e}")
except KeyboardInterrupt:
    print("Çıkış yapılıyor...")
finally:
    if 'ser' in locals() and ser.is_open:
        ser.close()
