import serial
import time

# COM port numarasını kendi bilgisayarına göre güncelle
PORT = 'COM5' 
# En yaygın Baud Rate değerleri 9600 veya 115200'dür
BAUD_RATE = 115200 

try:
    ser = serial.Serial(PORT, BAUD_RATE, timeout=1)
    print(f"{PORT} portuna bağlanıldı. Veri bekleniyor...")
    
    while True:
        if ser.in_waiting > 0:
            # Gelen veriyi oku ve utf-8 olarak decode et
            line = ser.readline().decode('utf-8').strip()
            print("Gelen Veri:", line)
        time.sleep(0.1)

except serial.SerialException as e:
    print(f"Port hatası: {e}")
except KeyboardInterrupt:
    print("Çıkış yapılıyor...")
finally:
    if 'ser' in locals() and ser.is_open:
        ser.close()