#include <WiFi.h>
#include <WiFiUdp.h>

// --- PENGATURAN PENGGUNA ---
const char* ssid = "NAMA_WIFI_ANDA";
const char* password = "PASSWORD_WIFI_ANDA";
unsigned int udpPort = 4210; // Harus sama dengan di skrip Python
// -------------------------

// Salin definisi pin dari kode asli
// SESUAIKAN PIN INI DENGAN KONEKSI ESP32 ANDA
//Right motor
const int enableRightMotor = 5;  // Pin PWM (misal: GPIO 5)
const int rightMotorPin1 = 7;    // Pin Digital (misal: GPIO 7)
const int rightMotorPin2 = 8;    // Pin Digital (misal: GPIO 8)

//Left motor
const int enableLeftMotor = 6;   // Pin PWM (misal: GPIO 6)
const int leftMotorPin1 = 9;     // Pin Digital (misal: GPIO 9)
const int leftMotorPin2 = 10;    // Pin Digital (misal: GPIO 10)
// -------------------------

// Salin struct data
struct PacketData 
{
  byte lxAxisValue;
  byte lyAxisValue;
  byte rxAxisValue;
  byte ryAxisValue;
};
PacketData data;

// Salin variabel failsafe
unsigned long lastRecvTime = 0;

// Variabel untuk Jaringan
WiFiUDP udp;
char packetBuffer[255]; // Buffer untuk menampung data UDP

// Pengaturan ESP32 PWM (ledc)
const int PWM_FREQ = 5000;
const int PWM_RESOLUTION = 8; // Resolusi 8-bit (0-255), sama seperti analogWrite
const int RIGHT_MOTOR_CHANNEL = 0; // Channel PWM 0
const int LEFT_MOTOR_CHANNEL = 1;  // Channel PWM 1


// Salin fungsi rotateMotor()
// Fungsi ini diubah untuk menggunakan ledcWrite (ESP32) 
// sebagai ganti analogWrite (Arduino)
void rotateMotor(int rightMotorSpeed, int leftMotorSpeed)
{
  // Logika Motor Kanan
  if (rightMotorSpeed < 0)
  {
    digitalWrite(rightMotorPin1, LOW);
    digitalWrite(rightMotorPin2, HIGH);    
  }
  else if (rightMotorSpeed > 0)
  {
    digitalWrite(rightMotorPin1, HIGH);
    digitalWrite(rightMotorPin2, LOW);
  }
  else
  {
    digitalWrite(rightMotorPin1, LOW);
    digitalWrite(rightMotorPin2, LOW);
  }
  
  // Logika Motor Kiri
  if (leftMotorSpeed < 0)
  {
    digitalWrite(leftMotorPin1, LOW);
    digitalWrite(leftMotorPin2, HIGH);
  }
  else if (leftMotorSpeed > 0)
  {
    digitalWrite(leftMotorPin1, HIGH);
    digitalWrite(leftMotorPin2, LOW);
  }
  else
  {
    digitalWrite(leftMotorPin1, LOW);
    digitalWrite(leftMotorPin2, LOW);      
  }  

  // Gunakan ledcWrite (ESP32) menggantikan analogWrite (Arduino)
  ledcWrite(RIGHT_MOTOR_CHANNEL, abs(rightMotorSpeed));
  ledcWrite(LEFT_MOTOR_CHANNEL, abs(leftMotorSpeed));    
}

void setup()
{
  Serial.begin(115200);
  
  // Setup pin motor (sama seperti asli)
  pinMode(enableRightMotor, OUTPUT);
  pinMode(rightMotorPin1, OUTPUT);
  pinMode(rightMotorPin2, OUTPUT);
  
  pinMode(enableLeftMotor, OUTPUT);
  pinMode(leftMotorPin1, OUTPUT);
  pinMode(leftMotorPin2, OUTPUT);

  // Setup PWM (ledc) untuk ESP32
  ledcSetup(RIGHT_MOTOR_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(enableRightMotor, RIGHT_MOTOR_CHANNEL);
  
  ledcSetup(LEFT_MOTOR_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(enableLeftMotor, LEFT_MOTOR_CHANNEL);

  // Set motor ke 0 saat awal
  rotateMotor(0, 0);
  
  // Koneksi ke WiFi
  Serial.print("Menghubungkan ke ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung!");
  Serial.print("Alamat IP: ");
  Serial.println(WiFi.localIP());

  // Mulai UDP
  udp.begin(udpPort);
  Serial.print("Mendengarkan UDP di port ");
  Serial.println(udpPort);
}

void loop()
{
  String dataString;
  
  // Cek apakah ada paket UDP masuk
  int packetSize = udp.parsePacket();
  if (packetSize)
  {
    // Baca paket
    int len = udp.read(packetBuffer, 255);
    if (len > 0) {
      packetBuffer[len] = 0;
    }
    dataString = String(packetBuffer);

    // Sekarang kita memiliki dataString, kita bisa gunakan
    // logika yang SAMA PERSIS dengan kode receiver asli
    
    // Parsing data
    sscanf(dataString.c_str(), "%d,%d,%d,%d", &data.lxAxisValue, &data.lyAxisValue, &data.rxAxisValue, &data.ryAxisValue);
    
    // Logika Throttle (gas/rem)
    int throttle = map(data.lyAxisValue, 254, 0, -255, 255);
    
    // Logika Steering (belok)
    int steering = map(data.rxAxisValue, 0, 254, -255, 255);
    
    int motorDirection = 1;
    if (throttle < 0) // Mundur
    {
      motorDirection = -1;
    }
  
    // Logika Mixing
    int rightMotorSpeed, leftMotorSpeed;
    rightMotorSpeed =  abs(throttle) - steering;
    leftMotorSpeed =  abs(throttle) + steering;
    
    // Batasi kecepatan
    rightMotorSpeed = constrain(rightMotorSpeed, 0, 255);
    leftMotorSpeed = constrain(leftMotorSpeed, 0, 255);
    
    // Gerakkan motor
    rotateMotor(rightMotorSpeed * motorDirection, leftMotorSpeed * motorDirection);
    
    // Setel ulang timer failsafe
    lastRecvTime = millis();      
  }
  
  // Bagian else ini adalah untuk failsafe
  // (Logika failsafe yang sama persis)
  unsigned long now = millis();
  if ( now - lastRecvTime > 1000 ) // Sinyal hilang setelah 1 detik
  {
    // Hentikan motor
    rotateMotor(0, 0);
  }
}