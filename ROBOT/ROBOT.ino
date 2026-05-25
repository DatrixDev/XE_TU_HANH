#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <PS2X_lib.h>

#define PS2_DAT 12
#define PS2_CMD 7
#define PS2_SEL 10
#define PS2_CLK 13

// Mạch công suất dẫn động (Bánh xe)
#define RDIR 11
#define RPWM 6
#define LDIR 9
#define LPWM 5

// Mạch L298N (Động cơ cơ cấu phụ)
const int IN3 = 8;  
const int IN4 = 4;
const int ENB = 3; 

// Kênh Servo trên PCA9685
#define SERVO0 0
#define SERVO1 12
#define SERVO2 13
#define SERVO3 14

// Xung cho Servo 360 độ
#define STOP_PULSE 307
#define RIGHT_SLOW 345
#define LEFT_SLOW 285

int servo3State = 0;

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);
PS2X ps2x;
int error = 0; // Biến toàn cục

void setup() {
  Serial.begin(9600);
  
  // Khởi tạo chân bánh xe
  pinMode(LDIR, OUTPUT);
  pinMode(RDIR, OUTPUT);
  pinMode(LPWM, OUTPUT);
  pinMode(RPWM, OUTPUT);

  // Khởi tạo chân động cơ phụ
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, 0);

  // Khởi tạo mạch PCA9685 điều khiển Servo
  pwm.begin();      
  pwm.setPWMFreq(50);
  stopAll(); // Dừng toàn bộ servo lúc khởi động

  // Khởi tạo tay cầm PS2 (Bỏ chữ 'int' để ghi đè lên biến toàn cục)
  error = ps2x.config_gamepad(PS2_CLK, PS2_CMD, PS2_SEL, PS2_DAT, true, true);

  if (error == 0)
    Serial.println("PS2 OK");
  else
    Serial.println("PS2 ERROR");
}

void loop() {
  // Bỏ qua loop nếu tay cầm lỗi
  if (error != 0) return;

  // CHỈ ĐỌC TAY CẦM 1 LẦN TRONG MỖI VÒNG LẶP
  ps2x.read_gamepad(false, 0);

  // ==========================================
  // 1. ĐIỀU KHIỂN CƠ CẤU ĐỘNG CƠ PHỤ (Đổi sang Tam giác / X)
  // ==========================================
  if (ps2x.Button(PSB_TRIANGLE)) {
    Serial.println("LOG: Bam Tam Giac (Dong co phu tien)"); 
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 255); 
  } 
  else if (ps2x.Button(PSB_CROSS)) {
    Serial.println("LOG: Bam Chu X (Dong co phu lui)"); 
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    analogWrite(ENB, 255); 
  } 
  else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
    analogWrite(ENB, 0);
  }

  // ==========================================
  // 2. ĐIỀU KHIỂN DI CHUYỂN BÁNH XE (D-PAD)
  // ==========================================
  if (ps2x.Button(PSB_PAD_UP)) {
    Serial.println("TIEN");
    speed_run(200, 200);
  }
  else if (ps2x.Button(PSB_PAD_DOWN)) {
    Serial.println("LUI");
    speed_run(-200, -200);
  }
  else if (ps2x.Button(PSB_PAD_LEFT)) {
    Serial.println("QUA TRAI");
    speed_run(-200, 200);
  }
  else if (ps2x.Button(PSB_PAD_RIGHT)) {
    Serial.println("QUA PHAI");
    speed_run(200, -200);
  }
  else {
    speed_run(0, 0);
  }

  // ==========================================
  // 3. ĐIỀU KHIỂN SERVO 360 QUA JOYSTICK & NÚT BẤM
  // ==========================================
  int LX = ps2x.Analog(PSS_LX);
  if (LX < 100) servoLeft(SERVO0);
  else if (LX > 150) servoRight(SERVO0);
  else stopServo(SERVO0);

  int RX = ps2x.Analog(PSS_RX);
  if (RX < 100) servoLeft(SERVO1);
  else if (RX > 150) servoRight(SERVO1);
  else stopServo(SERVO1);

  // Đổi nút cho SERVO2 để tránh trùng với D-PAD rẽ trái/phải bánh xe
  if (ps2x.Button(PSB_SQUARE)) { 
    servoLeft(SERVO2);
  }
  else if (ps2x.Button(PSB_CIRCLE)) {
    servoRight(SERVO2);
  }
  else {
    stopServo(SERVO2);
  }

  int LY = ps2x.Analog(PSS_LY);
  if (LY < 90) {
    macroForward();
  }
  else if (LY > 165) {
    macroBackward();
  }
  else {
    if (LX >= 100 && LX <= 150) {
      stopMacroABC();
    }
  }

  // Khóa/Mở trạng thái Servo 3
  if (ps2x.ButtonPressed(PSB_R2)) {
    servo3State = 1;
  }
  if (ps2x.Button(PSB_L2)) {
    servo3State = 0;
    servoRight(SERVO3);
  }
  else {
    if (servo3State == 1) servoLeft(SERVO3);
    else stopServo(SERVO3);
  }

  delay(20); // Giảm delay tổng xuống 20ms để tay cầm mượt hơn
}

// ==========================================
// HÀM CHẠY ĐỘNG CƠ ĐÃ ĐƯỢC FIX LỖI GIÁ TRỊ ÂM
// ==========================================
void speed_run(int leftSpeed, int rightSpeed) {
  if (leftSpeed < 0) {
    analogWrite(LPWM, 255 + leftSpeed); // Ví dụ: 255 + (-200) = 55
    digitalWrite(LDIR, HIGH);
  } else if (leftSpeed >= 0) {
    analogWrite(LPWM, leftSpeed);
    digitalWrite(LDIR, LOW);
  }
  
  if (rightSpeed < 0) {
    analogWrite(RPWM, 255 + rightSpeed);
    digitalWrite(RDIR, HIGH);
  } else if (rightSpeed >= 0) {
    analogWrite(RPWM, rightSpeed);
    digitalWrite(RDIR, LOW);
  }
}

// ==========================================
// CÁC HÀM CON ĐIỀU KHIỂN SERVO 360
// ==========================================
void servoLeft(int ch) {
  pwm.setPWM(ch, 0, LEFT_SLOW);
}

void servoRight(int ch) {
  pwm.setPWM(ch, 0, RIGHT_SLOW);
}

void stopServo(int ch) {
  pwm.setPWM(ch, 0, STOP_PULSE);
}

void stopAll() {
  stopServo(SERVO0);
  stopServo(SERVO1);
  stopServo(SERVO2);
  stopServo(SERVO3);
}

void macroForward() {
  servoRight(SERVO0);
  servoLeft(SERVO1);
}

void macroBackward() {
  servoLeft(SERVO0);
  servoRight(SERVO1);
}

void stopMacroABC() {
  stopServo(SERVO0);
  stopServo(SERVO1);
}