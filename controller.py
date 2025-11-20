import socket
import time
import threading
from pyPS4Controller.controller import Controller

# --- KONFIGURASI ---
ESP32_IP = "192.168.1.100"  # SESUAIKAN dengan IP yang muncul di Serial Monitor Arduino
UDP_PORT = 4210             # Harus SAMA dengan 'udpPort' di Arduino
INTERFACE_PATH = "/dev/input/js0" # Cek dengan command 'ls /dev/input/'
# -------------------

# Global variable untuk menyimpan posisi stick terkini
# Default 0.0 (Tengah/Diam)
controller_state = {
    "lx": 0.0,
    "ly": 0.0,
    "rx": 0.0,
    "ry": 0.0
}

# Flag agar thread aman dimatikan
running = True

# --- LOGIKA MAPPING (Sesuai kebutuhan Arduino: Byte 0-254) ---
def map_and_adjust(value):
    """
    Mengubah input Joystick (-1.0 s/d 1.0) menjadi format byte (0-254).
    Nilai 127 adalah titik tengah (diam).
    """
    # 1. Konversi dari Float (-1.0 s/d 1.0) ke Skala Besar (0 s/d 1023)
    #    Mirip logic map() di Arduino
    value_0_1023 = int((value + 1.0) * 511.5)

    # 2. Deadband Logic (Agar motor tidak bunyi saat stick diam di tengah)
    #    Rentang 500-530 dianggap tengah (127)
    if 500 <= value_0_1023 <= 530:
        return 127
    
    # 3. Mapping Atas (> 530 menjadi 127-254)
    elif value_0_1023 > 530:
        return int(127 + (value_0_1023 - 530) * (254 - 127) / (1023 - 530))
    
    # 4. Mapping Bawah (< 500 menjadi 0-127)
    else:
        return int(0 + (value_0_1023 - 0) * (127 - 0) / (500 - 0))

# --- CLASS PENGENDALI PS4 ---
class MyPS4Controller(Controller):
    def __init__(self, **kwargs):
        Controller.__init__(self, **kwargs)

    # Handler untuk Stick Kiri (Throttle di Arduino menggunakan 'ly')
    def on_L3_x_at(self, value):
        # Nilai raw hardware: -32767 s/d 32767
        controller_state["lx"] = value / 32767.0

    def on_L3_y_at(self, value):
        controller_state["ly"] = value / 32767.0

    # Handler untuk Stick Kanan (Steering di Arduino menggunakan 'rx')
    def on_R3_x_at(self, value):
        controller_state["rx"] = value / 32767.0

    def on_R3_y_at(self, value):
        controller_state["ry"] = value / 32767.0

# --- THREAD PENGIRIM UDP ---
def udp_sender():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    print(f"Siap mengirim data ke {ESP32_IP}:{UDP_PORT}...")

    while running:
        try:
            # Ambil nilai terkini dan konversi ke 0-254
            val_lx = map_and_adjust(controller_state["lx"])
            val_ly = map_and_adjust(controller_state["ly"])
            val_rx = map_and_adjust(controller_state["rx"])
            val_ry = map_and_adjust(controller_state["ry"])

            # Format String SAMA PERSIS dengan sscanf Arduino: "%d,%d,%d,%d"
            # Contoh kirim: "127,254,100,127"
            packet = f"{val_lx},{val_ly},{val_rx},{val_ry}\n"

            # Kirim Packet
            sock.sendto(packet.encode(), (ESP32_IP, UDP_PORT))

            # Delay 10ms (100x per detik) agar Arduino tidak overload
            time.sleep(0.01)
        
        except Exception as e:
            print(f"Error Network: {e}")
            time.sleep(1)

    sock.close()

# --- PROGRAM UTAMA ---
if __name__ == "__main__":
    try:
        # 1. Jalankan Thread Pengirim Data (Background)
        sender_thread = threading.Thread(target=udp_sender)
        sender_thread.daemon = True # Agar mati otomatis saat program close
        sender_thread.start()

        # 2. Jalankan Loop Controller (Blocking)
        print(f"Mencari controller di {INTERFACE_PATH}...")
        ps4 = MyPS4Controller(interface=INTERFACE_PATH, connecting_using_ds4drv=False)
        ps4.listen()

    except KeyboardInterrupt:
        print("\nBerhenti...")
        running = False