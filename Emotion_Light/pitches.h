#include <Adafruit_NeoPixel.h>
#include "LedControl.h"
#include "pitches.h"
#include <DHT.h>
#include <Servo.h>
#include <Adafruit_NeoPixel.h>
#include "LedControl.h"
#include "pitches.h"
#include <DHT.h>
#include <Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define DIN 13
#define CLK 11
#define CS  12

#define JOY_X A1
#define JOY_Y A2
#define JOY_BTN 2

#define BUZZER_PIN 9

#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

#define LDR_PIN A0
int lightLevel = 0;

#define SERVO_PIN 3
Servo moodServo;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define PIN 6
#define NUMPIXELS 64   // 8x8

Adafruit_NeoPixel matrix(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

LedControl lc = LedControl(DIN, CLK, CS, 1);

int cursorX = 3;
int cursorY = 3;
unsigned long lastCursorMove = 0;
const unsigned long CURSOR_DELAY = 150;
bool needRedraw = true;

bool selected = false;
bool emojiDrawn = false;
int emotion = -1;

float temperature = 0;
float humidity = 0;

unsigned long lastServoUpdate = 0;
int servoPos = 90;
int servoDir = 1;
unsigned long servoStartTime = 0;
bool servoActive = false;
const unsigned long SERVO_DURATION = 10000;

bool showEncouragement = true;

// Emoji-uri
byte happy[8] = {
  B00111100,
  B01000010,
  B10100101,
  B10000001,
  B10100101,
  B10011001,
  B01000010,
  B00111100
};

byte sad[8] = {
  B00111100,
  B01000010,
  B10100101,
  B10000001,
  B10011001,
  B10100101,
  B01000010,
  B00111100
};

byte angry[8] = {
  B00111100,
  B01000010,
  B10100101,
  B10000001,
  B10111101,
  B10000001,
  B01000010,
  B00111100
};

byte calm[8] = {
  B00000000,
  B00100100,
  B00000000,
  B00000000,
  B01000010,
  B00111100,
  B00000000,
  B00000000
};

byte anxious[8] = {
  B00111100,
  B01000010,
  B10100101,
  B10011001,
  B10100101,
  B10000001,
  B01000010,
  B00111100
};

void setup() {
  Serial.begin(9600);
  delay(200);
  Wire.begin();
  delay(200);

  // oled display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("\nOLED NU a pornit");
    while(true); // oprește tot dacă nu pornește
  }

  display.clearDisplay();
  oledWelcome();
  delay(3000);
  display.clearDisplay();
  display.display();

  //servo motor
  moodServo.write(90);//poziția naturală

  //senzor de temperatură și umiditate DHT11
  dht.begin();

  //matrice LED RED
  pinMode(JOY_BTN, INPUT_PULLUP);

  lc.shutdown(0, false);
  lc.setIntensity(0, 8);
  lc.clearDisplay(0);

  //matrice RGB
  matrix.begin();
  matrix.setBrightness(40);
  matrix.show();

  //buzzer pasiv
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
   updateServo();

   updateOLED();

    readDHT();

    static unsigned long lastLDR = 0;
    if(millis() -  lastLDR > 500){
      lastLDR = millis();
      readLDR();
      Serial.print("Lumina: ");
      Serial.println(lightLevel);
    }

  if (!selected) {
    moveCursor();
    if(needRedraw){
      drawBase();
      drawCursor();
      needRedraw = false;
    }
    
    if (digitalRead(JOY_BTN) == LOW) {
      checkEmotion();
      delay(300);
    }
  } else {
    displayEmotion();
  }
}

//functii pentru navigarea pe matricea de LED-uri si selectarea emotiei
void moveCursor() {
  if (millis() - lastCursorMove < CURSOR_DELAY) return;

  int x = analogRead(JOY_X);
  int y = analogRead(JOY_Y);

  bool moved = false;

  if (x < 300 && cursorX > 0) {
    cursorX--;
    moved = true;
  }
  else if (x > 700 && cursorX < 7) {
    cursorX++;
    moved = true;
  }

  if (y < 300 && cursorY > 0) {
    cursorY--;
    moved = true;
  }
  else if (y > 700 && cursorY < 7) {
    cursorY++;
    moved = true;
  }

  if (moved) {
    lastCursorMove = millis();
    needRedraw = true;
  }
}

void drawBase() {
  lc.clearDisplay(0);
  // LED-uri emoție
  lc.setLed(0, 3, 0, true); // joy
  lc.setLed(0, 3, 7, true); // sad
  lc.setLed(0, 7, 3, true); // angry
  lc.setLed(0, 0, 3, true); // calm
  lc.setLed(0, 3, 3, true); // anxious
}

void drawCursor() {
  lc.setLed(0, cursorX, cursorY, true);
}

void checkEmotion() {
  if (cursorX == 3 && cursorY == 0) emotion = 0;
  else if (cursorX == 3 && cursorY == 7) emotion = 1;
  else if (cursorX == 7 && cursorY == 3) emotion = 2;
  else if (cursorX == 0 && cursorY == 3) emotion = 3;
  else if (cursorX == 3 && cursorY == 3) emotion = 4;

  if (emotion != -1){
    selected = true;
    servoActive = true;
    servoStartTime = millis();
    moodServo.attach(SERVO_PIN);
    servoPos = 90;
    servoDir = 1;
    moodServo.write(servoPos);

    servoActive = true;
    servoStartTime = millis();
  }
}


//funcții care generează mișcarea luminilor, sugestivă fiecărei emoții
//fericire (sparkle dance)
void rgbHappyDance(){
  for(int step = 0; step < 10; step++){
    for(int i =0; i < 64 ;i++){
      matrix.setPixelColor(
        i,
        random(visualBrightness() - 40, visualBrightness()),
        random(100,visualBrightness()),
        0
      );
    }
    matrix.show();
    delay(visualSpeedFast());
  }
}

//tritete (wave lent)
void rgbSadWave(){
  for(int shift = 0; shift < 8; shift++){
    matrix.clear();
    for(int row = 0; row < 8; row++){
      int index = row * 8 + (row + shift) % 8;
      matrix.setPixelColor(index,0,0,120);
    }
    matrix.show();
    delay(visualSpeedSlow());
  }
}

//furie (puls puternic)
void rgbAngryPulse(){
  int intensity = hot() ? visualBrightness() + 20 : visualBrightness();
  for(int k = 0; k < angryPulses(); k++){
    matrix.fill(matrix.Color(intensity,0,0));
    matrix.show();
    delay(visualSpeedFast());
    matrix.clear();
    matrix.show();
    delay(visualSpeedFast());
  }
}

//calm (ritm regulat)
void rgbCalmBreath(){
  for(int b = 0; b <= 150; b+=5){
    matrix.fill(matrix.Color(0,b,b/2));
    matrix.show();
    delay(visualSpeedSlow());
  }
  for(int b = 150; b >= 0; b-=5){
    matrix.fill(matrix.Color(0,b,b/2));
    matrix.show();
    delay(visualSpeedSlow());
  }
}

//anxietate (fliker haotic)
void rgbAnxiousFlicker(){
  int chaos = humid() ? 2 * visualChaos() : visualChaos();
  for (int i = 0; i < chaos; i++){
    matrix.fill(matrix.Color(visualBrightness(),0,visualBrightness()));
    matrix.show();
    delay(random(40,120));
    matrix.clear();
    matrix.show();
    delay(random(30,100));
  }
}

//sunetele sugestive pentru fiecare emoție
//fericire (note crescătoare )
void soundHappy(){
  int melody[] = {NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5, NOTE_G4};
  int duration[] = {200,200,200,300,300};

  for(int i = 0; i < 5; i++){
    tone(BUZZER_PIN, melody[i], duration[i]);
    delay(duration[i]*1.3);
  }
  noTone(BUZZER_PIN);
}

//tristete (note lente, joase)
void soundSad(){
  int melody[] = {NOTE_G4, NOTE_E4, NOTE_D4,NOTE_C4};
  int duration[] = {400,500,600,800};

  for(int i = 0; i < 4; i++){
    tone(BUZZER_PIN,melody[i],duration[i]);
    delay(duration[i]*1.2);
  }
  noTone(BUZZER_PIN);
}

//furie  (sunet scurt, agresiv)
void soundAngry(){
  int melody[] = {NOTE_A4, NOTE_A4, NOTE_G4};
  int duration[] = {150,150,300};

  for(int i =0; i < 3; i++){
    tone(BUZZER_PIN,  NOTE_G4, 120);
    delay(200);
  }
  noTone(BUZZER_PIN);
}

//calm (respirație sonoră, calmă)
void soundCalm(){
  int melody[] = {NOTE_C4, NOTE_E4, NOTE_D4, NOTE_C4};
  int duration[] = {400, 400, 500, 600};

  for(int i = 0; i < 4; i++){
    tone(BUZZER_PIN, melody[i], duration[i]);
    delay(duration[i]*1.3);
  }
    noTone(BUZZER_PIN);
}

//anxietate (pulsații neregulate)
void soundAnxious(){
  int melody[] = {NOTE_E4, NOTE_D4, NOTE_E4, NOTE_D4};
  int duration[] = {180, 220, 180, 300};

  for(int i = 0; i < 4; i++){
   tone(BUZZER_PIN, melody[i], duration[i]);
   delay(random(150, 300));
  }
  noTone(BUZZER_PIN);
}

//citirea senzorului DHT11
void readDHT(){
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if(!isnan(t) && !isnan(h)){
    temperature = t;
    humidity = h;
  }
}

bool hot() {return temperature >= 26;}
bool cold() {return temperature <= 20;}
bool humid() {return humidity >= 60;}

//fericire (cald = mai energic; rece = mai blând)
int happyDelay(){
  if(hot()) return 60;
  if(cold()) return 180;
  return 120;
}

//tristețe (rece = mai lent; cald = puțin mai rapid)
int sadDelay(){
  if(cold()) return 220;
  return 140;
}

//furie (cald = mai agresiv)
int angryPulses(){
  if(hot()) return 8;
  return 5;
}

//calm (interval ideal 21-25 de grade C)
bool perfectCalm(){
  return (temperature >= 21 && temperature <= 25);
}

//anxietate (umidiate mare = haos crescut)
int anxiousFlickers(){
  if(humid()) return 18;
  return 10;
}

//fotorezistor-ul
int ldrMapped = 0;

void readLDR(){
  lightLevel = analogRead(LDR_PIN);

  ldrMapped = constrain(lightLevel, 100, 900);
}

uint8_t visualBrightness(){
  return map(ldrMapped, 900, 100, 30, 120);
}

//lumină => energic
int visualSpeedFast(){
  return map(ldrMapped, 900, 100, 220, 80);
}

//întuneric => lent, apăsător
int visualSpeedSlow(){
  return map(ldrMapped, 900, 100, 350, 150);
}

//haos
int visualChaos(){
  return map(ldrMapped, 900, 100, 50, 10);
}

//servo motorul și mișcărie sugestive pentru fiecare emoție
void updateServo() {
  if (!servoActive) return;

  // oprire după durata totală
  if (millis() - servoStartTime >= SERVO_DURATION) {
    moodServo.write(90);
    delay(300);
    moodServo.detach();
    servoActive = false;
    return;
  }

  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate < 20) return;
  lastUpdate = millis();

  int minAngle = 70;
  int maxAngle = 110;

  // poți personaliza pe emoții
  switch (emotion) {
    case 0: minAngle = 80; maxAngle = 120; break; // happy
    case 1: minAngle = 70; maxAngle = 160; break; // sad
    case 2: minAngle = 85; maxAngle = 105; break; // angry
    case 3: minAngle = 30; maxAngle = 160;  break; // calm
    case 4: minAngle = 90; maxAngle = 110; break; // anxious
  }

  servoPos += servoDir;

  if (servoPos >= maxAngle || servoPos <= minAngle) {
    servoDir = -servoDir; // schimbă direcția
  }

  moodServo.write(servoPos);
}

//cazurile de funcționare a oled display-ului
//mesaj de bun venit
void oledWelcome(){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(10,5);
  display.println("Bun venit!");

  display.setCursor(10,15);
  display.println("Sunt aici pentru   tine.");

  display.display();
}

//ghidare la selecția emoției potrivite
void oledGuide(){
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);

  display.println("Cum te simti?");
  display.print("UP Calm ");
  display.println("DOWN Angry");
  display.print("-->Sad ");
  display.println(" <--Happy");
  display.println("MIDDLE Anxious");

  display.display();
}

//emoție+senzori
void oledEmotionStatus(){
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);

  display.print("Emotie: ");
  if (emotion == 0) display.println("Happy");
  else if (emotion == 1) display.println("Sad");
  else if (emotion == 2) display.println("Angry");
  else if (emotion == 3) display.println("Calm");
  else display.println("Anxious");

  display.print("Temp: ");
  display.print(temperature);
  display.println(" C");

  display.print("Umid: ");
  display.print(humidity);
  display.println(" %");

  display.print("Lumina: ");
  if(ldrMapped < 300) display.println("Puternica");
  else if (ldrMapped < 600) display.println("Medie");
  else display.println("Slaba");

  display.display();
}

//mesaj de încurajare
void oledEncouragement() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  if (emotion == 0) display.println("Bucura-te!");
  else if (emotion == 1) display.println("E ok sa fii trist.");
  else if (emotion == 2) display.println("Respira adanc.");
  else if (emotion == 3) display.println("Pastreaza linistea.");
  else display.println("Esti in siguranta.");

  display.display();
}

//controlul central OLED
void updateOLED() {
  static unsigned long lastUpdate = 0;
  static unsigned long toogleTime = 0;

  if (millis() - lastUpdate < 500) return;
  lastUpdate = millis();

  if (!selected) {
    oledGuide();
    return;
  } 
  if(millis() - toogleTime > 300){
    showEncouragement = !showEncouragement;
    toogleTime = millis();
  }

  if(showEncouragement){
    oledEncouragement();
  } else
  {
    oledEmotionStatus();
  }
}

//Unirea tuturor componentelor și reprezentărilor emoțiilor
void displayEmotion() {

  static bool emojiDrawn = false;
  static bool soundPlayed = false;

  if(!emojiDrawn){
  lc.clearDisplay(0);
  byte* e;

  if(emotion == 3 && perfectCalm()){
    matrix.fill(matrix.Color(0,180,120));
  }

  if (emotion == 0) e = happy;
  else if (emotion == 1) e = sad;
  else if (emotion == 2) e = angry;
  else if (emotion == 3) e = calm;
  else e = anxious;

  for (int i = 0; i < 8; i++) {
    lc.setRow(0, i, e[i]);
  }
  emojiDrawn = true; //emoji-ul apare o singura data pe matricea LED
  }

  //sunetul aferent emoției
  if (!soundPlayed){
if (emotion == 0) soundHappy();
  else if (emotion == 1) soundSad();
  else if (emotion == 2) soundAngry();
  else if (emotion == 3) soundCalm();
  else soundAnxious();

  soundPlayed = true;
}

  //animatiile RGB ruleaza la infinit
  if(!servoActive){
  if (emotion == 0) {rgbHappyDance();}
  else if (emotion == 1) {rgbSadWave();}
  else if (emotion == 2) {rgbAngryPulse();}
  else if (emotion == 3) {rgbCalmBreath();}
  else {rgbAnxiousFlicker();}
  }
  
  //revenirea în meniul principal, prin apăsarea joystick-ului
if(digitalRead(JOY_BTN) == LOW){
  selected = false;
  emotion = -1;

  emojiDrawn = false;
  soundPlayed = false;
  
  moodServo.write(90);

  lc.clearDisplay(0);
  matrix.clear();
  matrix.show();

  drawBase();
  drawCursor();

  delay(300);
}
}



