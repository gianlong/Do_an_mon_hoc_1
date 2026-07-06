#include <WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Adafruit_NeoPixel.h>
#include <SPI.h>

// ================= CẤU HÌNH PHẦN CỨNG =================
#define PIN_LED        32    // Chân tín hiệu D32 nối với DIN của LED SK6812
#define NUM_LEDS       15    // Tổng số 15 mắt LED
#define BRIGHTNESS     255   // Độ sáng tổng

// 7-Segment Display (MAX7219)
const int CS_PIN = 4;

#define REG_DECODE_MODE  0x09
#define REG_INTENSITY    0x0A
#define REG_SCAN_LIMIT   0x0B
#define REG_SHUTDOWN     0x0C
#define REG_DISPLAY_TEST 0x0F

// Khởi tạo dải LED chuẩn SK6812 RGBW
Adafruit_NeoPixel ring = Adafruit_NeoPixel(NUM_LEDS, PIN_LED, NEO_GRBW + NEO_KHZ800);

// Định nghĩa các chân nút bấm
const int PIN_A = 13;
const int PIN_B = 14;
const int PIN_C = 26;
const int PIN_D = 27;

// ================= CẤU HÌNH WIFI & THỜI GIAN =================
const char* ssid     = "L18-30-01";
const char* password = "999911111";

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 25200, 60000); // GMT+7

// ================= BẢNG DỮ LIỆU CCT =================
struct CCTPoint {
  int time_mins;
  float cct;
};

const int NUM_POINTS = 49;
CCTPoint cct_table[NUM_POINTS] = {
  {360, 3100},   // 06:00
  {375, 3500},   // 06:15
  {390, 3900},   // 06:30
  {405, 4200},   // 06:45
  {420, 4500},   // 07:00
  {435, 4700},   // 07:15
  {450, 4900},   // 07:30
  {465, 5100},   // 07:45
  {480, 5250},   // 08:00
  {495, 5350},   // 08:15
  {510, 5450},   // 08:30
  {525, 5500},   // 08:45
  {540, 5550},   // 09:00
  {555, 5580},   // 09:15
  {570, 5600},   // 09:30
  {585, 5630},   // 09:45
  {600, 5650},   // 10:00
  {615, 5680},   // 10:15
  {630, 5700},   // 10:30
  {645, 5720},   // 10:45
  {660, 5750},   // 11:00
  {675, 5780},   // 11:15
  {690, 5800},   // 11:30
  {705, 5820},   // 11:45
  {720, 5850},   // 12:00
  {735, 5820},   // 12:15
  {750, 5800},   // 12:30
  {765, 5780},   // 12:45
  {780, 5750},   // 13:00
  {795, 5720},   // 13:15
  {810, 5700},   // 13:30
  {825, 5680},   // 13:45
  {840, 5650},   // 14:00
  {855, 5620},   // 14:15
  {870, 5580},   // 14:30
  {885, 5520},   // 14:45
  {900, 5450},   // 15:00
  {915, 5350},   // 15:15
  {930, 5250},   // 15:30
  {945, 5100},   // 15:45
  {960, 4900},   // 16:00
  {975, 4700},   // 16:15
  {990, 4400},   // 16:30
  {1005, 4100},  // 16:45
  {1020, 3700},  // 17:00
  {1035, 3300},  // 17:15
  {1050, 2800},  // 17:30
  {1065, 2200},  // 17:45
  {1080, 1900}   // 18:00 (Đáy)
};

// ================= BIẾN TOÀN CỤC =================
unsigned long lastLEDUpdate = 0;     // Lần cuối cùng cập nhật LED
unsigned long lastButtonCheck = 0;   // Lần cuối cùng kiểm tra nút
unsigned long buttonPressTimes[4] = {0, 0, 0, 0}; // Thời gian giữ nút
bool buttonPressed[4] = {false, false, false, false}; // Trạng thái nút

int displayHours = 6;        // Giờ hiển thị (mặc định 6)
int displayMinutes = 0;      // Phút hiển thị (mặc định 0)
bool incrementMode = true;   // true = tăng/giảm giờ, false = tăng/giảm phút (nút C)
bool displayMode = true;     // true = chế độ 1 (R, G, B, W riêng), false = chế độ 2 (trộn) (nút D)

// ================= HÀM 7-SEGMENT DISPLAY =================
void sendCommand(uint8_t reg, uint8_t data) {
  digitalWrite(CS_PIN, LOW);
  SPI.transfer(reg);
  SPI.transfer(data);
  digitalWrite(CS_PIN, HIGH);
}

void initMax7219() {
  for(int i = 0; i < 3; i++) {
    sendCommand(REG_SHUTDOWN, 0x01);     
    sendCommand(REG_DISPLAY_TEST, 0x00); 
    sendCommand(REG_SCAN_LIMIT, 0x03);   
    sendCommand(REG_DECODE_MODE, 0xFF);  
    sendCommand(REG_INTENSITY, 0x02);    
    delay(50);
  }

  sendCommand(1, 0x0F);
  sendCommand(2, 0x0F);
  sendCommand(3, 0x0F);
  sendCommand(4, 0x0F);
}

void displayTime(int hours, int minutes) {
  int h_tens = hours / 10;     
  int h_ones = hours % 10;     
  int m_tens = minutes / 10;   
  int m_ones = minutes % 10;   

  sendCommand(REG_SHUTDOWN, 0x01);
  sendCommand(1, h_tens);
  sendCommand(2, h_ones | 0x80);  // Thêm dấu thập phân
  sendCommand(3, m_tens);
  sendCommand(4, m_ones);
}

// ================= HÀM LẤY CCT =================
float getCCT(int current_mins) {
  if (current_mins < 360 || current_mins > 1080) return 0;
  
  for (int i = 0; i < NUM_POINTS - 1; i++) {
    if (current_mins >= cct_table[i].time_mins && current_mins <= cct_table[i+1].time_mins) {
      float t_diff = cct_table[i+1].time_mins - cct_table[i].time_mins;
      float cct_diff = cct_table[i+1].cct - cct_table[i].cct;
      float ratio = (current_mins - cct_table[i].time_mins) / t_diff;
      return cct_table[i].cct + (ratio * cct_diff);
    }
  }
  return 1900;
}

// ================= HÀM TÍNH PWM TỪ CCT =================
void calculatePWM(float T, int &pwm_W, int &pwm_R, int &pwm_B) {
  pwm_W = 0;
  pwm_R = 0;
  pwm_B = 0;
  
  if (T > 0) {
    float T_min = 1900.0, T_max = 5850.0;
    // Chuẩn hóa kênh Trắng
    float x_W = (pow(T, 4) - pow(T_min, 4)) / (pow(T_max, 4) - pow(T_min, 4));
    x_W = constrain(x_W, 0.0, 1.0);
    
    // Định luật Planck tính bức xạ Đỏ (660nm) và Xanh lam (450nm)
    float hc_k = 0.0143877;
    float x_R_pow = hc_k / (660e-9 * T);
    float x_B_pow = hc_k / (450e-9 * T);
    
    // Tỷ số H_RB = Đỏ / Xanh
    float H_RB = pow(450.0/660.0, 5) * ((exp(x_B_pow) - 1.0) / (exp(x_R_pow) - 1.0));
    float H_BR = 1.0 / H_RB;
    
    // Tính giá trị chuẩn hóa
    float x_R = (H_RB - 0.857) / (31.08 - 0.857);
    float x_B = (H_BR - 0.032) / (1.166 - 0.032);
    x_R = constrain(x_R, 0.0, 1.0);
    x_B = constrain(x_B, 0.0, 1.0);
    
    // Nội suy thực nghiệm tỷ lệ PWM (Đã loại bỏ Green)
    float pct_W = 0.20 + 0.60 * x_W; // Trắng: 20% -> 80%
    
    // TĂNG CƯỜNG ĐỘ ĐỎ để sáng tối đậm hơn, trộn ra màu hồng gắt hơn
    float pct_R = 1.0 * x_R;         // Đỏ: mở rộng dải từ 100% -> 0% (cũ là 0.70)
    
    float pct_B = 0.10 + 0.10 * x_B; // Xanh lam: 10% -> 20%
    
    pwm_W = round(200.0 * pct_W);
    pwm_R = round(200.0 * pct_R);    // Giá trị Đỏ giờ có thể lên tối đa 200
    pwm_B = round(200.0 * pct_B);
  }
}
// ================= HÀM CẬP NHẬT LED =================
void updateLEDs() {
  int current_mins = displayHours * 60 + displayMinutes;
  float T = getCCT(current_mins);
  
  // Đã xóa khai báo pwm_G
  int pwm_W, pwm_R, pwm_B;
  calculatePWM(T, pwm_W, pwm_R, pwm_B);
  
  // IN RA SERIAL TỶ LỆ PWM CỦA 3 MÀU
  Serial.print("Thoi gian: ");
  Serial.print(displayHours);
  Serial.print(":");
  if (displayMinutes < 10) Serial.print("0");
  Serial.print(displayMinutes);
  Serial.print(" | CCT: "); 
  Serial.print(T);
  Serial.print("K | PWM -> W: "); Serial.print(pwm_W);
  Serial.print(", R: "); Serial.print(pwm_R);
  Serial.print(", B: "); Serial.println(pwm_B);

  if (displayMode) {
    // Chế độ 1: LED 0-4 (W), 5-9 (R), 10-11 (B), + 3 LED cuối trộn W+R+B
    for (int i = 0; i < 5; i++) {
      ring.setPixelColor(i, 0, 0, 0, pwm_W);         // Kênh Trắng
    }
    for (int i = 5; i < 10; i++) {
      ring.setPixelColor(i, pwm_R, 0, 0, 0);         // Kênh Đỏ
    }
    for (int i = 10; i < 12; i++) {
      ring.setPixelColor(i, 0, 0, pwm_B, 0);         // Kênh Xanh Lam (Vị trí Green = 0)
    }
    // LED 12-14: Trộn RGBW (Nhưng cố định G = 0)
    for (int i = 12; i < 15; i++) {
      ring.setPixelColor(i, pwm_R, 0, pwm_B, pwm_W); // Trộn W, R, B
    }
  } else {
    // Chế độ 2: Tất cả 15 LED hiển thị màu trộn W, R, B
    for (int i = 0; i < NUM_LEDS; i++) {
      ring.setPixelColor(i, pwm_R, 0, pwm_B, pwm_W); // Vị trí tham số G bị thay bằng 0
    }
  }
  
  ring.show();
}
// ================= HÀM CẬP NHẬT 7-SEGMENT DISPLAY =================
void updateDisplay() {
  displayTime(displayHours, displayMinutes);
  Serial.print("Display updated: ");
  Serial.print(displayHours);
  Serial.print(":");
  if (displayMinutes < 10) Serial.print("0");
  Serial.println(displayMinutes);
}

// ================= HÀM XỬ LÝ NÚT BẤM =================
void handleButtonA() {
  Serial.println("Button A");
  if (incrementMode) {
    displayHours++;
    if(displayHours > 18) displayHours = 6;
    else if(displayHours == 18 && displayMinutes > 0) displayHours = 6;
  } else {
    // Tăng phút (15 phút mỗi lần)
    displayMinutes += 15;
    if (displayMinutes > 59) {
      displayMinutes = 0;
      displayHours++;
      if(displayHours > 18) displayHours = 6;
      else if(displayHours == 18 && displayMinutes > 0) displayHours = 6;
    }
  }
  updateDisplay();
  updateLEDs();
}

void handleButtonB() {
  Serial.println("Button B");
  if (incrementMode) {
    // Giảm giờ
    displayHours--;
    if (displayHours < 6) {
      if (displayMinutes > 0) displayHours = 17;
      else displayHours = 18;
    }; // Xoay vòng từ 6 về 18
  } else {
    // Giảm phút (15 phút mỗi lần)
    displayMinutes -= 15;
    if (displayMinutes < 0) {
      displayMinutes = 45;
      displayHours--;
      if (displayHours < 6) {
      if (displayMinutes > 0) displayHours = 17;
      else displayHours = 18;
      }; // Xoay vòng từ 6 về 18
    }
  }
  updateDisplay();
  updateLEDs();
}

void handleButtonC() {
  Serial.println("Button C");
  // Chuyển đổi giữa tăng giờ và tăng phút
  incrementMode = !incrementMode;
  Serial.print("Mode switched to: ");
  Serial.println(incrementMode ? "Hours" : "Minutes");
  updateDisplay();
}

void handleButtonD() {
  Serial.println("Button D");
  // Chuyển đổi chế độ hiển thị
  displayMode = !displayMode;
  Serial.print("Display mode: ");
  Serial.println(displayMode ? "Mode 1" : "Mode 2");
  updateDisplay();
  updateLEDs();
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Khởi tạo SPI và 7-segment display
  pinMode(CS_PIN, OUTPUT);
  digitalWrite(CS_PIN, HIGH);
  delay(1000);
  
  SPI.begin();
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  initMax7219();
  
  // Khởi tạo nút bấm
  pinMode(PIN_A, INPUT_PULLUP);
  pinMode(PIN_B, INPUT_PULLUP);
  pinMode(PIN_C, INPUT_PULLUP);
  pinMode(PIN_D, INPUT_PULLUP);
  
  // Khởi tạo LED ring
  ring.begin();
  ring.show();
  
  // Hiển thị trạng thái khởi động
  displayTime(6, 0);
  
  Serial.println("Connecting to WiFi...");
  
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    timeClient.begin();
    delay(1000);
    timeClient.update();
    
    // Lấy thời gian từ NTP
    int hour = timeClient.getHours();
    int minute = timeClient.getMinutes();
    
    // Kiểm tra xem thời gian có hợp lệ không (6:00 - 18:00)
    if (hour >= 6 && hour <= 18) {
      displayHours = hour;
      displayMinutes = minute;
    } else {
      // Nếu không hợp lệ, set thành 6:00
      displayHours = 6;
      displayMinutes = 0;
    }
    
    Serial.print("Time set to: ");
    Serial.print(displayHours);
    Serial.print(":");
    if (displayMinutes < 10) Serial.print("0");
    Serial.println(displayMinutes);
  } else {
    Serial.println("\nWiFi connection failed, setting default time to 6:00");
    displayHours = 6;
    displayMinutes = 0;
  }
  
  // Cập nhật hiển thị
  updateDisplay();
  updateLEDs();
  
  lastLEDUpdate = millis();
}
// ================= HÀM ĐỒNG BỘ THỜI GIAN THỰC =================
void syncToRealTime() {
  Serial.println("Dang dong bo lai voi thoi gian thuc...");
  timeClient.update(); // Cập nhật lại thời gian từ NTP
  
  int hour = timeClient.getHours();
  int minute = timeClient.getMinutes();
  
  // Kiểm tra nếu giờ thực nằm trong khoảng 6:00 - 18:00
  if (hour >= 6 && hour <= 18) {
    displayHours = hour;
    displayMinutes = minute;
  } else {
    // Nếu giờ thực nằm ngoài khung giờ này, tạm thời để ở 6:00
    displayHours = 6;
    displayMinutes = 0;
  }
  
  updateDisplay();
  updateLEDs();
  Serial.println("Dong bo thanh cong!");
}
// ================= LOOP =================
void loop() {
  unsigned long currentTime = millis();
  
  // Kiểm tra nút bấm mỗi 50ms (tránh bounce)
  if (currentTime - lastButtonCheck >= 50) {
    lastButtonCheck = currentTime;
    
    if (digitalRead(PIN_A) == LOW && !buttonPressed[0]) {
      buttonPressed[0] = true;
      handleButtonA();
      delay(20);
    } else if (digitalRead(PIN_A) == HIGH) {
      buttonPressed[0] = false;
    }
    
    if (digitalRead(PIN_B) == LOW && !buttonPressed[1]) {
      buttonPressed[1] = true;
      handleButtonB();
      delay(20);
    } else if (digitalRead(PIN_B) == HIGH) {
      buttonPressed[1] = false;
    }
    
    // Xử lý nút C (Nhấn nhả: Đổi chế độ chỉnh | Nhấn giữ > 1s: Đồng bộ giờ thực)
    if (digitalRead(PIN_C) == LOW) {
      if (!buttonPressed[2]) {
        buttonPressed[2] = true;
        buttonPressTimes[2] = millis(); // Bắt đầu bấm giờ khi nhấn nút
      }
    } else { // Khi nhả nút C ra
      if (buttonPressed[2]) {
        buttonPressed[2] = false;
        unsigned long pressDuration = millis() - buttonPressTimes[2]; // Tính thời gian đã giữ nút
        
        if (pressDuration > 1000) { 
          // Nhấn giữ lâu hơn 1 giây -> Gọi hàm cập nhật thời gian thực
          syncToRealTime();
        } else if (pressDuration > 50) { 
          // Nhấn nhả bình thường -> Đổi chế độ như cũ
          handleButtonC();
        }
      }
    }
    
    if (digitalRead(PIN_D) == LOW && !buttonPressed[3]) {
      buttonPressed[3] = true;
      handleButtonD();
      delay(20);
    } else if (digitalRead(PIN_D) == HIGH) {
      buttonPressed[3] = false;
    }
  }
  
  // Cập nhật LED và thời gian mỗi 1 phút (60000ms)
  if (currentTime - lastLEDUpdate >= 60000) {
    lastLEDUpdate = currentTime;
    
    // 1. Tự động tăng thêm 1 phút
    displayMinutes++;
    
    // 2. Xử lý logic khi số phút vượt quá 59
    if (displayMinutes > 59) {
      displayMinutes = 0;
      displayHours++;
      
      // Đảm bảo thời gian luôn xoay vòng trong khoảng 06:00 đến 18:00
      if (displayHours > 18) {
        displayHours = 6;
      } else if (displayHours == 18 && displayMinutes > 0) {
        displayHours = 6;
      }
    }

    // 3. Cập nhật lên màn hình 7 đoạn và dải LED
    updateDisplay(); 
    updateLEDs();
  }
}