/*
  Arduino Uno - 112 MHz 摩斯密碼發射器 (已修正 SPEED 指令編譯錯誤)
  原理：Timer1 產生 4 MHz 方波，7次諧波 = 112 MHz
  介面：Serial @ 9600 bps，輸入文字自動轉摩斯密碼
  接收：UV-K5 調至 112.000 MHz AM/NFM 模式
*/

// ========== 摩斯密碼表 ==========
const char* morseTable[] = {
  ".-",    "-...",  "-.-.",  "-..",   ".",     "..-.",  "--.",   "....",  // A-H
  "..",    ".---",  "-.-",   ".-..",  "--",    "-.",    "---",   ".--.",  // I-P
  "--.-",  ".-.",   "...",   "-",     "..-",   "...-",  ".--",   "-..-",  // Q-X
  "-.--",  "--..",  "-----", ".----", "..---", "...--", "....-", ".....", // Y-Z, 0-4
  "-....", "--...", "---..", "----."                                      // 5-9
};

// ========== 摩斯時序設定 (改為全域變數，支援執行期修改) ==========
int DOT_DURATION  = 100;   // 點 = 1 單位
int DASH_DURATION = 300;   // 劃 = 3 單位
int SYMBOL_SPACE  = 100;   // 符號內間隔 = 1 單位
int LETTER_SPACE  = 300;   // 字母間隔 = 3 單位
int WORD_SPACE    = 700;   // 單字間隔 = 7 單位

#define EMI_PIN 9  // OC1A 硬體輸出腳 (保持 #define 因不需修改)
bool transmitting = false;

void setup() {
  pinMode(EMI_PIN, OUTPUT);
  digitalWrite(EMI_PIN, LOW);
  
  // 初始化 Timer1 為 4 MHz 方波 (CTC 模式)
  TCCR1A = 0;
  TCCR1B = 0;
  OCR1A = 1;
  TCCR1A |= _BV(COM1A0);          // 比較匹配時翻轉 OC1A
  TCCR1B |= _BV(WGM12) | _BV(CS10); // CTC 模式, 無預分頻
  
  Serial.begin(9600);
  Serial.println(F("=== 112 MHz Morse Transmitter Ready ==="));
  Serial.println(F("Type text and press Enter to transmit"));
  Serial.println(F("Commands:"));
  Serial.println(F("  SOS       - Send SOS"));
  Serial.println(F("  SPEED n   - Set dot duration (50-200ms)"));
  Serial.println(F("  STOP      - Stop transmission"));
  Serial.println();
}

void loop() {
  static String inputBuffer = "";
  
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (inputBuffer.length() > 0) {
        processCommand(inputBuffer);
        inputBuffer = "";
      }
    } else {
      inputBuffer += c;
    }
  }
}

void processCommand(String cmd) {
  cmd.trim();
  
  if (cmd.equalsIgnoreCase("STOP")) {
    transmitting = false;
    carrierOff();
    Serial.println(F("[Transmission stopped]"));
    return;
  }
  
  if (cmd.startsWith("SPEED ")) {
    int newSpeed = cmd.substring(6).toInt();
    if (newSpeed >= 50 && newSpeed <= 200) {
      DOT_DURATION  = newSpeed;
      DASH_DURATION = newSpeed * 3;
      SYMBOL_SPACE  = newSpeed;
      LETTER_SPACE  = newSpeed * 3;
      WORD_SPACE    = newSpeed * 7;
      Serial.print(F("Speed set to "));
      Serial.print(newSpeed);
      Serial.println(F(" ms per dot"));
    } else {
      Serial.println(F("Error: Speed must be 50-200"));
    }
    return;
  }
  

  transmitting = true;
  Serial.print(F("Transmitting: "));
  Serial.println(cmd);
  transmitText(cmd);
  Serial.println(F("[Done]"));
  transmitting = false;
}

void transmitText(String text) {
  text.toUpperCase();
  for (int i = 0; i < text.length() && transmitting; i++) {
    char c = text.charAt(i);
    if (c == ' ') {
      delay(WORD_SPACE);
    } else if (c >= 'A' && c <= 'Z') {
      transmitMorseChar(morseTable[c - 'A']);
      delay(LETTER_SPACE);
    } else if (c >= '0' && c <= '9') {
      transmitMorseChar(morseTable[26 + (c - '0')]);
      delay(LETTER_SPACE);
    } else if (c == '.') {
      transmitMorseChar(".-.-.-"); delay(LETTER_SPACE);
    } else if (c == ',') {
      transmitMorseChar("--..--"); delay(LETTER_SPACE);
    } else if (c == '?') {
      transmitMorseChar("..--.."); delay(LETTER_SPACE);
    }
  }
}

void transmitMorseChar(const char* morse) {
  if (!transmitting) return;
  for (int i = 0; morse[i] != '\0' && transmitting; i++) {
    if (morse[i] == '.') {
      carrierOn(); delay(DOT_DURATION); carrierOff();
    } else if (morse[i] == '-') {
      carrierOn(); delay(DASH_DURATION); carrierOff();
    }
    delay(SYMBOL_SPACE);
  }
}

inline void carrierOn()  { TCCR1A |= _BV(COM1A0); }
inline void carrierOff() { TCCR1A &= ~_BV(COM1A0); digitalWrite(EMI_PIN, LOW); }