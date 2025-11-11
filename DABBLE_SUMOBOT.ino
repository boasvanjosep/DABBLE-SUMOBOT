#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <DabbleESP32.h>

// PIN MOTOR A (RODA KIRI)
const int inA1 = 21;    // IN1 Motor A (di-attach ke channel PWM A1)
const int inA2 = 22;    // IN2 Motor A (di-attach ke channel PWM A2)
// PIN MOTOR B (RODA KANAN)
const int inB1 = 18;    // IN1 Motor B (di-attach ke channel PWM B1)
const int inB2 = 19;    // IN2 Motor B (di-attach ke channel PWM B2)

/* PWM settings :
- Pakai 4 channel (satu channel per pin IN1/IN2) agar bisa kontrol arah pada H-bridge
  (IN1 = PWM & IN2 = LOW -> maju, IN1 = LOW & IN2 = PWM -> mundur)
- pwmFreq = 5000 (5 kHz) -> pertimbangan antara noise audible dan switching loss.
- pwmResolution = 8 -> resolusi 8-bit (0..255)
*/
const int pwmChannelA1 = 0;
const int pwmChannelA2 = 1;
const int pwmChannelB1 = 2;
const int pwmChannelB2 = 3;
const int pwmFreq = 5000;
const int pwmResolution = 8; // 8-bit (nilai 0..255)

// Kecepatan konstan (tidak berubah oleh tombol)
const int SPEED = 255; // full speed

// Batas Nilai Speed berdasarkan Resolusi PWM
int clampSpeed(int s) {
  if (s > 255) return 255;
  if (s < -255) return -255;
  return s;
}

void setMotorA(int speed) { // Prosedur maju & mundur Motor A (Roda Kiri)
  speed = clampSpeed(speed);
  if (speed > 0) {
    ledcWrite(pwmChannelA1, speed);
    ledcWrite(pwmChannelA2, 0);
  } else if (speed < 0) {
    ledcWrite(pwmChannelA1, 0);
    ledcWrite(pwmChannelA2, -speed);
  } else {
    ledcWrite(pwmChannelA1, 0);
    ledcWrite(pwmChannelA2, 0);
  }
}

void setMotorB(int speed) { // Prosedur maju & mundur Motor B (Roda Kanan)
  speed = clampSpeed(speed);
  if (speed > 0) {
    ledcWrite(pwmChannelB1, speed);
    ledcWrite(pwmChannelB2, 0);
  } else if (speed < 0) {
    ledcWrite(pwmChannelB1, 0);
    ledcWrite(pwmChannelB2, -speed);
  } else {
    ledcWrite(pwmChannelB1, 0);
    ledcWrite(pwmChannelB2, 0);
  }
}

void stopAll() { // Prosedur stop
  setMotorA(0);
  setMotorB(0);
}

void spinRight(int speed) { // Prosedur spin kanan (in-place)
  speed = clampSpeed(speed);
  setMotorA(speed);
  setMotorB(-speed);
}

void spinLeft(int speed) { // Prosedur spin kiri (in-place)
  speed = clampSpeed(speed);
  setMotorA(-speed);
  setMotorB(speed);
}

void printKeyState() {
  Serial.print("KeyPressed: ");
  if (GamePad.isUpPressed())    { Serial.print("Up "); }
  if (GamePad.isDownPressed())  { Serial.print("Down "); }
  if (GamePad.isLeftPressed())  { Serial.print("Left "); }
  if (GamePad.isRightPressed()) { Serial.print("Right "); }

  if (GamePad.isSquarePressed())   { Serial.print("Square "); } 
  if (GamePad.isCirclePressed())   { Serial.print("Circle "); } 
  // Triangle & Cross dihapus fungsinya, tapi masih bisa ditampilkan jika ditekan
  if (GamePad.isCrossPressed())    { Serial.print("Cross "); }  
  if (GamePad.isTrianglePressed()) { Serial.print("Triangle "); } 

  if (GamePad.isStartPressed())  { Serial.print("Start "); }
  if (GamePad.isSelectPressed()) { Serial.print("Select "); }
  Serial.print('\t');
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // Inisialisasi Dabble (Bluetooth) dengan nama device
  Dabble.begin("Sixa6"); // Nama bluetooth Esp32
  Serial.println("Dabble GamePad ready. Tunggu koneksi...");

  // Set semua pin motor sebagai OUTPUT
  pinMode(inA1, OUTPUT);
  pinMode(inA2, OUTPUT);
  pinMode(inB1, OUTPUT);
  pinMode(inB2, OUTPUT);

  // Setup channel LEDC (frekuensi dan resolusi) lalu attach channel ke pin fisik
  ledcSetup(pwmChannelA1, pwmFreq, pwmResolution);
  ledcAttachPin(inA1, pwmChannelA1);

  ledcSetup(pwmChannelA2, pwmFreq, pwmResolution);
  ledcAttachPin(inA2, pwmChannelA2);

  ledcSetup(pwmChannelB1, pwmFreq, pwmResolution);
  ledcAttachPin(inB1, pwmChannelB1);

  ledcSetup(pwmChannelB2, pwmFreq, pwmResolution);
  ledcAttachPin(inB2, pwmChannelB2);

  // Memastikan motor berhenti saat start
  stopAll();
  Serial.println("Motor Control Ready");
  Serial.print("Initial SPEED: ");
  Serial.println(SPEED);
}

void loop() {
  Dabble.processInput(); // Dipanggil untuk membaca input dari smartphone

  if (GamePad.isUpPressed() && GamePad.isCirclePressed()) { // Up + Circle => maju + belok kanan
    Serial.println("Forward-Right (gentle) [Up + Circle]");
    setMotorA(SPEED);        
    setMotorB(SPEED / 2);    
  }
  else if (GamePad.isUpPressed() && GamePad.isSquarePressed()) { // Up + Square => maju + belok kiri
    Serial.println("Forward-Left (gentle) [Up + Square]");
    setMotorA(SPEED / 2);    
    setMotorB(SPEED);        
  }
  else if (GamePad.isDownPressed() && GamePad.isCirclePressed()) { // Down + Circle => mundur + belok kanan
    Serial.println("Backward-Right (gentle) [Down + Circle]");
    setMotorA(-SPEED);       
    setMotorB(-SPEED / 2);   
  }
  else if (GamePad.isDownPressed() && GamePad.isSquarePressed()) { // Down + Square => mundur + belok kiri
    Serial.println("Backward-Left (gentle) [Down + Square]");
    setMotorA(-SPEED / 2);   
    setMotorB(-SPEED);       
  }
  else if (GamePad.isUpPressed()) { // Maju saja (kedua roda penuh)
    Serial.println("Forward");
    setMotorA(SPEED);
    setMotorB(SPEED);
  }
  else if (GamePad.isDownPressed()) { // Mundur saja (kedua roda penuh mundur)
    Serial.println("Backward");
    setMotorA(-SPEED);
    setMotorB(-SPEED);
  }
  
  else if (GamePad.isRightPressed()) { // Belok kanan: kiri penuh, kanan diam
    Serial.println("Turn Right (pivot): left full, right stop");
    setMotorA(SPEED);    
    setMotorB(0);        
  }
  else if (GamePad.isLeftPressed()) { // Belok kiri: kanan penuh, kiri diam
    Serial.println("Turn Left (pivot): right full, left stop");
    setMotorA(0);        
    setMotorB(SPEED);    
  }
  else if (GamePad.isCirclePressed()) { // Berputar di tempat ke kanan
    Serial.println("Spin Right (Circle)");
    spinRight(SPEED);
  }
  else if (GamePad.isSquarePressed()) { // Berputar di tempat ke kiri
    Serial.println("Spin Left (Square)");
    spinLeft(SPEED);
  }
  else {
    stopAll(); // Otomatis berhenti jika tidak ada input gerak
  }

  delay(50); // Seberapa cepat tombol merespon
}