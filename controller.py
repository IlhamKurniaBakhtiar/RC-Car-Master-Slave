import pygame
import socket
import time

# --- PENGATURAN ---
ESP32_IP = "192.168.1.100"  # GANTI DENGAN IP ESP32 ANDA
UDP_PORT = 4210
STICK_THRESHOLD = 0.8  # Seberapa jauh stik harus didorong (0.0 - 1.0)
# --------------------

# Inisialisasi Pygame dan Joystick
pygame.init()
pygame.joystick.init()

if pygame.joystick.get_count() == 0:
    print("Tidak ada joystick terdeteksi! Hubungkan controller.")
    exit()

joystick = pygame.joystick.Joystick(0)
joystick.init()
print(f"Controller terdeteksi: {joystick.get_name()}")

# Inisialisasi UDP Socket
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
print(f"Mengirim data ke {ESP32_IP}:{UDP_PORT}")

# Variabel untuk melacak perintah terakhir
last_command_sent = ""

try:
    while True:
        # Proses event Pygame
        pygame.event.pump()

        # Baca sumbu yang relevan
        # Sumbu 1: Left Stick Y (ly) (-1.0 Atas, 1.0 Bawah)
        # Sumbu 2: Right Stick X (rx) (-1.0 Kiri, 1.0 Kanan)
        ly_val = joystick.get_axis(1)
        rx_val = joystick.get_axis(2)

        command = "5"  # Default: carStop()

        # Prioritas 1: Gerakan Maju / Mundur
        if ly_val < -STICK_THRESHOLD:
            command = "3"  # carForward()
        elif ly_val > STICK_THRESHOLD:
            command = "4"  # carBackward()
        
        # Prioritas 2: Gerakan Belok (hanya jika tidak maju/mundur)
        elif rx_val < -STICK_THRESHOLD:
            command = "1"  # carLeft()
        elif rx_val > STICK_THRESHOLD:
            command = "2"  # carRight()

        # Hanya kirim data jika perintah berubah (lebih efisien)
        if command != last_command_sent:
            sock.sendto(command.encode(), (ESP32_IP, UDP_PORT))
            last_command_sent = command
            # print(f"Mengirim Perintah: {command}") # Uncomment untuk debug

        # Jeda singkat
        time.sleep(0.02)

except KeyboardInterrupt:
    print("\nProgram dihentikan.")
finally:
    # Kirim perintah STOP terakhir kali untuk keamanan
    sock.sendto("5".encode(), (ESP32_IP, UDP_PORT))
    joystick.quit()
    pygame.quit()
    sock.close()