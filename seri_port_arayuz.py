import tkinter as tk
from tkinter import scrolledtext, ttk
import serial
import serial.tools.list_ports
import threading
from datetime import datetime
import sys

class SerialReaderApp:
    def __init__(self, root):
        self.root = root
        self.root.title("STM32 ECU - Seri Port Arayüzü")
        self.root.geometry("600x450")
        
        self.serial_port = None
        self.read_thread = None
        self.is_reading = False
        
        # Üst Panel (Bağlantı)
        top_frame = tk.Frame(root)
        top_frame.pack(pady=10, fill=tk.X, padx=10)
        
        tk.Label(top_frame, text="COM Port:").pack(side=tk.LEFT)
        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(top_frame, textvariable=self.port_var, width=15)
        self.port_combo.pack(side=tk.LEFT, padx=5)
        self.refresh_ports()
        
        self.refresh_btn = tk.Button(top_frame, text="Yenile", command=self.refresh_ports)
        self.refresh_btn.pack(side=tk.LEFT, padx=5)
        
        self.connect_btn = tk.Button(top_frame, text="Bağlan", command=self.connect, bg="lightgreen")
        self.connect_btn.pack(side=tk.LEFT, padx=5)
        
        self.disconnect_btn = tk.Button(top_frame, text="Kopar", command=self.disconnect, bg="salmon", state=tk.DISABLED)
        self.disconnect_btn.pack(side=tk.LEFT, padx=5)
        
        # Ekran Alanı
        self.text_area = scrolledtext.ScrolledText(root, wrap=tk.WORD, width=70, height=18, font=("Consolas", 11), bg="#1e1e1e", fg="#00ff00")
        self.text_area.pack(pady=5, padx=10, fill=tk.BOTH, expand=True)
        self.text_area.insert(tk.END, "STM32 Bağlantısı Bekleniyor...\n")
        
        # Alt Panel (Komutlar)
        bottom_frame = tk.Frame(root)
        bottom_frame.pack(pady=10, fill=tk.X, padx=10)
        
        # Bu buton bilgisayarın o anki saatini STM32'ye yollar
        self.sync_btn = tk.Button(bottom_frame, text="💻 Bilgisayarın Saatini STM32'ye Eşitle", command=self.sync_time, bg="lightblue", font=("Arial", 10, "bold"))
        self.sync_btn.pack(side=tk.LEFT, fill=tk.X, expand=True)

    def refresh_ports(self):
        ports = serial.tools.list_ports.comports()
        self.port_combo['values'] = [port.device for port in ports]
        if ports:
            self.port_combo.current(0)
            
    def connect(self):
        port = self.port_var.get()
        if not port: return
        try:
            # Baud rate CDC'de önemli değildir ancak standart olarak 115200 açılır
            self.serial_port = serial.Serial(port, 115200, timeout=1)
            self.is_reading = True
            self.read_thread = threading.Thread(target=self.read_from_port, daemon=True)
            self.read_thread.start()
            
            self.connect_btn.config(state=tk.DISABLED)
            self.disconnect_btn.config(state=tk.NORMAL)
            self.text_area.insert(tk.END, f"\n--- {port} BAĞLANTISI BAŞARILI ---\n\n")
            self.text_area.see(tk.END)
        except Exception as e:
            self.text_area.insert(tk.END, f"\n[HATA]: {e}\n")
            self.text_area.see(tk.END)
            
    def disconnect(self):
        self.is_reading = False
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
        self.connect_btn.config(state=tk.NORMAL)
        self.disconnect_btn.config(state=tk.DISABLED)
        self.text_area.insert(tk.END, f"\n--- BAĞLANTI KAPATILDI ---\n")
        self.text_area.see(tk.END)
        
    def read_from_port(self):
        while self.is_reading and self.serial_port and self.serial_port.is_open:
            try:
                if self.serial_port.in_waiting > 0:
                    data = self.serial_port.readline().decode('utf-8', errors='ignore')
                    if data:
                        self.text_area.insert(tk.END, data)
                        self.text_area.see(tk.END)
            except Exception:
                break
                
    def sync_time(self):
        if self.serial_port and self.serial_port.is_open:
            now = datetime.now()
            # Koda uyumlu TIME:YYMMDDHHMMSS formatı
            cmd = now.strftime("TIME:%y%m%d%H%M%S")
            self.serial_port.write(cmd.encode('utf-8'))
            self.text_area.insert(tk.END, f">>> BİLGİSAYAR SAATİ GÖNDERİLDİ: {now.strftime('%d/%m/%Y %H:%M:%S')} <<<\n")
            self.text_area.see(tk.END)

if __name__ == "__main__":
    root = tk.Tk()
    app = SerialReaderApp(root)
    root.mainloop()
