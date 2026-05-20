#define CUSTOM_SETTINGS
#define INCLUDE_GAMEPAD_MODULE
#include <Dabble.h>
#include <avr/interrupt.h>

#define RDIR 11
#define RPWM 6
#define LDIR 9
#define LPWM 5
// #define BUZZER 4 
int mode_run = 0;

#define TRIG_LEFT 10
#define TRIG_RIGHT 4
#define TRIG_FRONT 7

#define ECHO_LEFT 12
#define ECHO_RIGHT 13
#define ECHO_FRONT 8
int KHOANG_CACH_CHUAN = 5;  
int KET_TRUOC = 9;         
int KET_HONG = 15;         
int THOANG_CUA = 30;          

int TOC_DO_NEN = 50;         
int TOC_DO_CUA_TRAI = 100;    
int TOC_DO_CUA_PHAI = 100;    

float Kp_mecung = 8.0;  

float Kd_mecung = 18.0;    
float Ki_phai = 0;  

   
float Ki_trai = 0;    

float cambientrai;
float cambientruoc;
float cambienphai; 
float lasterror_phai = 0;
float lasterror_trai = 0;





int addr = 0;
volatile int lastPos;
volatile unsigned char isCalib = 0;
volatile int servoPwm;
volatile unsigned char sensor;
unsigned int sensorValue[8];
unsigned int sensorPID[8];
unsigned int black_value[8];
unsigned int white_value[8];
unsigned int compare_value[8];

int speed_run_forward;
int cnt = 0;
unsigned char pattern, start;
int line = 0;
int RememberLine = 0;
float kp;
int kd;
unsigned long lastLogTime = 0;
unsigned long calibStartTime = 0;
bool ready = false;
int motorL = 0;
int motorR = 0;
void setup() {
  Dabble.begin(115200, 2, 3);

  pinMode(LDIR, OUTPUT);
  pinMode(RDIR, OUTPUT);
  pinMode(LPWM, OUTPUT);
  pinMode(RPWM, OUTPUT);

  digitalWrite(RDIR, LOW);
  digitalWrite(LDIR, LOW);

  speed_run(0, 0);
  pattern = 10;
  start = 0;
//  pinMode(BUZZER, OUTPUT);
digitalWrite(BUZZER, HIGH);

// for (int i = 2000; i < 3500; i += 500) {
//   beep(100);
//   delay(100);
// }
  timer_init();
    isCalib = 0;
  Serial.begin(9600);
}

void timer_init() {
  ASSR = (0 << EXCLK) | (0 << AS2);
  TCCR2A = (0 << COM2A1) | (0 << COM2A0) | (0 << COM2B1) | (0 << COM2B0) | (0 << WGM21) | (0 << WGM20);
  TCCR2B = (0 << WGM22) | (1 << CS22) | (1 << CS21) | (1 << CS20);
  TCNT2 = 0xB2;
  OCR2A = 0x00;
  OCR2B = 0x00;
  TIMSK2 = (0 << OCIE2B) | (0 << OCIE2A) | (1 << TOIE2);
}



ISR(TIMER2_OVF_vect) {
  TCNT2 = 0xB2;
  read_sensor();
  cnt++;
}

void loop() {
if (mode_run == 0) {
    if (start == 0) {
  Dabble.processInput();

  if (isCalib == 0) {
    if (GamePad.isSquarePressed()) {
      isCalib = 1;
      ready = false;
      calibStartTime = millis();
      speed_run(0, 40);
      delay(1000);        
      speed_run(0, 0);
      Serial.println("BAT DAU HOC LINE - QUO SENSOR QUA LAI");
    }
  } 
  else {
    updateLine();
    bool du3s = (millis() - calibStartTime >= 5000);
    bool coDenTrang = true;
      for (int i = 0; i < 8; i++) {
        if ((white_value[i] - black_value[i]) <= 100) {
          coDenTrang = false;
        }
      }

    if (du3s && coDenTrang && !ready) {
      delay(100);
      ready = true;
          speed_run(-40, 40); 
          delay(1000);        
          speed_run(0, 0);
      start = 1;
      isCalib = 0;
      pattern = 10;
      speed_run_forward = 0;
    }

    // if (GamePad.isStartPressed() && ready) {
    //   beep(300);
    //   Serial.println("START");
    //   start = 1;
    //   isCalib = 0;
    //   speed_run_forward = 0;
    // }
  }
}


Dabble.processInput();
switch (pattern) {
case 10:

  if (GamePad.isCrossPressed()) {
    Serial.println("CHAY 50");
    speed_run_forward = 50;
    cnt = 0;
    pattern = 9;

  }

  else if (GamePad.isTrianglePressed()) {
    Serial.println("CHAY 70");
    speed_run_forward = 70;
    cnt = 0;
    pattern = 9;

  }

  else if (GamePad.isCirclePressed()) {
    Serial.println("TEST PID (0)");
    speed_run_forward = 0;
cnt = 0;
    pattern = 9;

  }

  break;
        case 9:
          
          if (cnt >= 80) {    
            cnt = 0;
            pattern = 11;
            Serial.println("-> VAO PID");
            break;
          }
          runforwardline(speed_run_forward); 
          break;
    case 11:
         if (sensorMask(0x01) == 0x01) {
        RememberLine = 1;
        cnt = 0;
      } else if (sensorMask(0x80) == 0x80) {
        RememberLine = -1;
        cnt = 0;
      }




      if (sensor == 0b00000000) {  
        if (RememberLine != 0) {
          if (RememberLine == 1) {
            pattern = 12;
            handleAndSpeed(40, speed_run_forward);
          } else if (RememberLine == -1) {
            pattern = 12;
            handleAndSpeed(-40, speed_run_forward);
          } else pattern = 100;  
        } else {                
          speed_run(0, 0);       
        }
        break;
      } else runforwardline(speed_run_forward); 
      if (sensorMask(0b00111100) != 0b00000000) {
        if (cnt > 50) RememberLine = 0;
      }
      break;
    case 12:
    Serial.println("VAO CASE 12");
      if (RememberLine == 1) {
        speed_run(100, -40);
        pattern = 21;
        break;
      } else if (RememberLine == -1) {
        speed_run(-40, 100);
        pattern = 31;
        break;
      } else {
        pattern = 11;
        break;
      }
    case 21:
      speed_run(100, -40);
      if (sensorMask(0xff) != 0) {
        speed_run(60, 60 / 2);
        pattern = 22;
      }
      break;
    case 22:
      speed_run(60, 60 / 2);
      if (sensorMask(0xfc) != 0) {
        pattern = 11;
        // RememberLine = 0;
        // line = 0;
      }
      break;


    case 31:
      speed_run(-40, 100);
      if (sensorMask(0xff) != 0) {
        speed_run(60 / 2, 60);
        pattern = 32;
      }
      break;
    case 32:
      speed_run(60 / 2, 60);
      if (sensorMask(0x3f) != 0) {
        pattern = 11;
        // RememberLine = 0;
        // line = 0;
      }
      break;
    case 100:
      speed_run(0, 0);
      break;
    default:
      pattern = 11;
      break;
  }
  if (millis() - lastLogTime > 1000) {   
  lastLogTime = millis();

  Serial.print("Pat:");
  Serial.print(pattern);

  Serial.print(" | Sens:");
  for (int i = 7; i >= 0; i--) {
    Serial.print((sensor >> i) & 1);
  }

  Serial.print(" | Nhớ:");
  Serial.print(RememberLine);

  Serial.print(" | Lệch:");
  Serial.print(lastPos);

Serial.print(" | PID:");
Serial.print(servoPwm);

Serial.print(" | Base:");
Serial.print(speed_run_forward);
Serial.print(" | L:");
Serial.print(motorL);
Serial.print(" | R:");
Serial.print(motorR);
  Serial.println();
}
}

else if (mode_run == 1) {
    doccambien();
    if (cambientruoc < KET_TRUOC && cambienphai < KET_HONG && cambientrai < KET_HONG) {        
      QuayDau();
    }
    else if (cambientruoc < KET_TRUOC && cambienphai < KET_HONG) {        
      QueoTrai();
    }
    else if (cambientruoc < KET_TRUOC) {
      QueoPhai();
    }
    else {
      if (cambientruoc > 30 && cambienphai > 30 && cambientrai > 30) {
        speed_run(0, 0);
      }
      else {
        if (cambienphai > (KET_HONG + 10) && cambientrai < KET_HONG) {
          BamTrai();
        } else {
          BamPhai();

        }
      }
    }
    delay(15);
  }

}
void runforwardline(int tocdo) {
  switch (sensor) {
    case 0b00000000:
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b00011000:
    case 0b00001000:
    case 0b00010000:
    case 0b00111000:
    case 0b00011100:
      line = 0;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b00111100:
case 0b00111110:
    case 0b01111110:

      line = 0;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b00001100:
    case 0b00000100:
    case 0b00001110:
    case 0b00011110:
      line = 1;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b00000110:
    case 0b00000010:
    case 0b00000111:
      line = 2;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b00000011:
    case 0b00000001:
    case 0b00001111:
    case 0b00011111:
    case 0b00111111:
      line = 3;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b00110000:
    case 0b00100000:
    case 0b01110000:
    case 0b01111000:
      line = -1;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b01100000:
    case 0b01000000:
    case 0b11100000:
      line = -2;
      handleAndSpeed(servoPwm, tocdo);
      break;
    case 0b11000000:
    case 0b10000000:
    case 0b11110000:
    case 0b11111000:
    case 0b11111100:

      line = -3;
      handleAndSpeed(servoPwm, tocdo);
      break;
   case 0b11111111:
  Serial.println("GAP VACH DEN - STOP");
  speed_run(40, 40); 
  delay(300);  ///////////////////////////////////////////////////////////////////
  mode_run = 1;
  pattern = 100;
  lasterror_phai = 0;   
  lasterror_trai = 0;
  pattern = 100;     
  return;
  }
}
void updateLine() {
  for (int i = 0; i < 8; i++) {
    Serial.print(sensorValue[i]);
    if (black_value[i] == 0) black_value[i] = 1100;
    if (sensorValue[i] < black_value[i]) black_value[i] = sensorValue[i];
    if (sensorValue[i] > white_value[i]) white_value[i] = sensorValue[i];
    compare_value[i] = (black_value[i] + white_value[i]) / 2;
    Serial.print(" C:");
    Serial.print(compare_value[i]);
    Serial.print("      ");
  }
  Serial.println();
 
}

void handleAndSpeed(int angle, int speed1) {
  int speedLeft;
  int speedRight;
  if ((speed1 + angle) > 255) {
    speed1 = 255 - angle;
  }
  if ((speed1 - angle) > 255) {
    speed1 = 255 + angle;
  }
  speedLeft = speed1 + angle;
  speedRight = speed1 - angle;
    motorL = speedLeft;
motorR = speedRight;
  speed_run(speedLeft, speedRight);
}
void speed_run(int speedDC_left, int speedDC_right)  
{

  if (speedDC_left < 0) {
    analogWrite(LPWM, 255 + speedDC_left);
    digitalWrite(LDIR, HIGH);
  } else if (speedDC_left >= 0) {
    speedDC_left = speedDC_left;
    analogWrite(LPWM, speedDC_left);
    digitalWrite(LDIR, LOW);
  }
  if (speedDC_right < 0) {
    analogWrite(RPWM, 255 + speedDC_right);
    digitalWrite(RDIR, HIGH);
  } else if (speedDC_right >= 0) {
    speedDC_right = speedDC_right;
    analogWrite(RPWM, speedDC_right);
    digitalWrite(RDIR, LOW);
  }
}
void read_sensor() {
  unsigned char temp = 0;
  unsigned int sum = 0;
  unsigned long avg = 0;
  int i, iP, iD;
  int iRet;
  //line đen
  sensorValue[0] = 1023 - analogRead(A0);
  sensorValue[1] = 1023 - analogRead(A1);
  sensorValue[2] = 1023 - analogRead(A2);
  sensorValue[3] = 1023 - analogRead(A3);
  sensorValue[4] = 1023 - analogRead(A4);
  sensorValue[5] = 1023 - analogRead(A5);
  sensorValue[6] = 1023 - analogRead(A6);
sensorValue[7] = 1023 - analogRead(A7);
  // line trắng
  // sensorValue[0] =  analogRead(A0);
  // sensorValue[1] =  analogRead(A1);
  // sensorValue[2] =  analogRead(A2);
  // sensorValue[3] =  analogRead(A3);
  // sensorValue[4] =  analogRead(A4);
  // sensorValue[5] =  analogRead(A5);
  // sensorValue[6] =  analogRead(A6);
  // sensorValue[7] =  analogRead(A7);
  for (int j = 0; j < 8; j++) {
    if (isCalib == 0) {
      if (sensorValue[j] < black_value[j])
        sensorValue[j] = black_value[j];
      if (sensorValue[j] > white_value[j])
        sensorValue[j] = white_value[j];
      sensorPID[j] = map(sensorValue[j], black_value[j], white_value[j], 0, 1000);
    }
    temp = temp << 1;
    if (sensorValue[j] > compare_value[j]) {
      temp |= 0x01;
    } else {
      temp &= 0xfe;
    }
    sensor = temp;
  }
  for (int j = 0; j < 8; j++) {
    avg += (long)(sensorPID[j]) * ((j)*1000);
    sum += sensorPID[j];
  }
if (sum == 0) return;
i = (int)((avg / sum) - 3500);
  kp = 1;
  kd = 12;
  iP = kp * i;
  iD = kd * (lastPos - i);
  iRet = (iP - iD);
  if ((iRet < -4000)) {
    iRet = 0;
  }
  servoPwm = iRet / 30;
  lastPos = i;
}
// void beep(int timer) {
//   digitalWrite(BUZZER, LOW);  
//   delay(timer);
//   digitalWrite(BUZZER, HIGH); 
// }
void Stop() {
  speed_run(0, 0);
}
unsigned char sensorMask(unsigned char mask) {
  return (sensor & mask);
}
int check90() {
  if (sensorMask(0x0f)) return 1;
  if (sensorMask(0xf0)) return -1;
}







float tinhKhoangCach(int trig, int echo) {
  pinMode(trig, OUTPUT);
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  
  pinMode(echo, INPUT);

  float duration = pulseIn(echo, HIGH, 20000);
  float distance = duration / 58.0;
  
  if (distance == 0) distance = 80.0; 
  return distance;
}

void doccambien()
{
  cambientrai  = tinhKhoangCach(TRIG_LEFT, ECHO_LEFT);
  delay(5); 
  cambientruoc = tinhKhoangCach(TRIG_FRONT, ECHO_FRONT);
  delay(5);
  cambienphai  = tinhKhoangCach(TRIG_RIGHT, ECHO_RIGHT);

  if (millis() - lastLogTime > 1500) {
    lastLogTime = millis();

    Serial.print("cambientruoc = "); Serial.print(cambientruoc);
    Serial.print(" | cambienphai = "); Serial.print(cambienphai);
    Serial.print(" | cambientrai = "); Serial.println(cambientrai);
    Serial.println("----------------");
  }
}


void QueoPhai()
{
  speed_run(TOC_DO_CUA_TRAI, -40);
  delay(160); 
  
  unsigned long timeout = millis();
  while (cambientruoc < THOANG_CUA) {
    doccambien();
    if (millis() - timeout > 600) break; 
  }
  
  speed_run(0, 0); 
  delay(60); 
}

void QueoTrai()
{
  speed_run(-40, TOC_DO_CUA_PHAI);
  delay(160);
  
  unsigned long timeout = millis();
  while(cambientruoc < THOANG_CUA) {
    doccambien();        
    if (millis() - timeout > 600) break;
  }
  
  speed_run(0, 0);
  delay(60);
}

void QuayDau()
{
  speed_run(-60, 100);
  delay(380);         
  unsigned long timeout = millis();
  while(cambientruoc < THOANG_CUA) {
    doccambien();        
    if (millis() - timeout > 1000) break;
  }
  
  speed_run(0, 0);
  delay(60);
}
void BamPhai() {
    float P, D;
    int error = KHOANG_CACH_CHUAN - cambienphai; 
    
    P = error * Kp_mecung;
    D = Kd_mecung * (error - lasterror_phai); 
    int out = P + D;
    
    lasterror_phai = error;
    
    handleAndSpeed(-out, TOC_DO_NEN);
}

void BamTrai() {
    float P, D;
    int error = KHOANG_CACH_CHUAN - cambientrai; 
    
    P = error * Kp_mecung;
    D = Kd_mecung * (error - lasterror_trai); 
    int out = P + D;
    
    lasterror_trai = error;
    
    handleAndSpeed(out, TOC_DO_NEN);
}