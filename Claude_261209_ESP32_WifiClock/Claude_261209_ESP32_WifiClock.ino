// Claude_261209_ESP32_WifiClock.ino
// k6jca
//
// Change log (modifications from revision: "Claude_261205_ESP32_WifiClock.ino"):
// 1.  Change the number of intensity time slots from 4 to 8, and give each of the 
//     seven colors their own intensity tables (IS (e.g. display current) and duty cycle).
// 2.  Change serial port test 't' from always being red to being the current clock's color.
// 3.  Allow display color to be changed using the top button while in display-test mode 
//     (tests l,t,d, and 6).
//
//
// Written entirely using Claude AI with prompts from me, k6jca, and incorporating
// open-source firmware from Adrian Black.
//
// This project modifies an existing clock kit available from Amazon:
//      https://www.amazon.com/dp/B0CQR3NTHP?ref=ppx_yo2ov_dt_b_fed_asin_title&th=1
//      (This same clock design seems to be sold by other suppliers, too).
//      This kit uses HU-058 board with the DS1302 RTC IC, NOT the HU-058D board 
//      that ships with the ESP8266 (and has no RTC IC). This is important!   Note that the  
//      RTC function is used in this project to continue displaying accurate time if the WiFi 
//      connection is temporarily lost.
//
// The basis for this project is the clock project described in "Adrian's Digital Basement",
//      Youtube URL:  https://www.youtube.com/watch?v=vgfV_IGmhGA.  This is an excellent
//      video, and it has a link to source code (which Claude incorporated for me into this sketch)
//      https://github.com/misterblack1/HU-058_ESPHome/tree/main/firmware/esp32/panel-test/src
//
//      Note that my clock's features are slightly different from those described in the
//      YouTube video:
//      1.  Control is done entirely with the 2 buttons on the clock -- it does NOT use EspHome.
//      2.  Time can be displayed as 12 hour local time, 24 hour local time, or 24 hour UTC (GMT) time.
//      3.  A DS1302 RTC allows time to be displayed if WiFi is temporarily lost.
//      4.  Display brightness changes with Ambient lighting, using the included-in-kit photo-resistor.
//          This can be handy to lower the display's brightness in a dark room.
//          Different colors have different minimum dimness -- Red and Blue will be the faintest,
//          and Green, Yellow (actually yellowish-green), Cyan, Magenta, and White will appear brighter
//          when at their dimmest levels.
//          Also, in addition to using current to adjust display brightness, the drivers' "anode" pins are
//          made active/inactive as a PWM signal in which there are 8 time slots -- inactive turns off the LEDs
//          being driven.  Minimum ON time will be 1 slot ON (active) and the other 7 OFF for the dimmest display, 
//          while maximum ON time (and thus max brightness) will be all 8 slots ON.
//      5.  I also included the kit's buzzer (driven by the ESP32 Dev Board's pin D27) for making beeps.
//      6.  Hardware mods (see blog post) to ensure the ESP32, running at 3.3V, has its I/O
//          voltages less than 3.6V (that is, NOT EXCEEDING MANUFACTURER'S SPECIFICATIONS!)
//
// Notes:
// ------
// Notes on Compiling using Arduino IDE:
//    1.  I'm using Arduino IDE 2.3.11
//    2.  When selecting the Board Manager via the IDE, use "esp32" by Espressif Systems
//        This needs to have a rev of at least 3.x, not 2.x -- I'm using 3.3.12
//    3.  Select ESP32 Dev Module (the usual choice for an ESP-WROOM-32 dev board).
//    4.  In Library Manager, install "WiFiManager" (by tzapu) -- I'm using version 2.0.17
//        And install "Rtc by Makuna" (by Michael C. Miller) -- I'm using version 2.5.0
//
//     Also Note:
//     o  Upload issues: some ESP32 dev boards need you to hold the BOOT button while
//        "Connecting..." appears during upload. A charge-only USB cable is also a 
//        common culprit if the port doesn't show up.
//     o  Serial Monitor: set it to 115200 baud for debugging output.
//
// First Time Setup Notes:  
//     (The very first time the clock is powered up, it will be an AP (Access Point),
//     which means that it will appear as its own network named ClockSetup.  You will need 
//     to join this network in lieu of your own, log into it (there's no password), 
//     and enter your network's SSID and Password in order to change it 
//     to use your WiFi.)
//
//    (Also note:  If using the ESP-WROOM-32, it only supports 2.4 GHz,
//    so 5 GHz only SSIDs will not appear.)
//
//    1.  Power up the clock. With no saved network, the display shows dashes and the ESP32 starts 
//        its own WiFi network called ClockSetup.
//    2.  On your phone or laptop, join ClockSetup from the WiFi list. It's open by default, 
//        so there's no password.
//    3.  A setup page should pop up automatically. If it doesn't, open a browser and go to 192.168.4.1.
//    4.  Tap Configure WiFi and pick your router's name from the scanned list (or type it in). 
//        Enter the password, and fill in the timezone field if you want to change it from the default.
//    5.  Tap Save. The clock leaves setup mode, joins your router, and fetches the time. 
//        The credentials are stored in flash, so it reconnects on its own after every power cycle.
//
// Buttons:
//     o  Button 1 (Bottom Button):
//           o  Brief tap cycles between 12 hour local time, 24 hour local time time, and 24 hour UTC time.
//           o  3 second press and the ClockSetup network comes back for 3 minutes.  If not
//              changed, it returns to its original (saved) WiFi credentials.
//     o  Button 2 (Top Button):
//            o  Brief tap cycles the display color. 
//            o  3 second press to erase the saved WiFi credentials and restarts the clock and
//               brings it up as the ClockSetup network access point for first-time setup.
//
// Clock Colon:
//    Colon should toggle ON/OFF once a second if the WiFi connection is good.
//    If WiFi is lost, Colon should remain ON.
//
// Serial Port on ESP32:
//    1.  This port is not operational while the ESP32 is in AP mode
//    2.  Baud rate is 115200 bps 
//
// Testing via the ESP32's Serial Port.  Note that either a space or a ? (followed by enter), when typed into the 
// Arduino IDE's Serial Monitor, invokes the following system-test menu:
// Commands:
//   l  lamp test, every LED red, IS 0x5");
//   t  2:12 AM in the current color");
//   d  1234 in red / green / blue / magenta");
//   6  week display -6- in blue");
//   w  toggle walk mode (one LED position per second)");
//   n  next walk step");
//   +  raise IS (brightness/current) [test mode only]");
//   -  lower IS (brightness/current) [test mode only]");
//   .  raise duty (lit time per COM pair) [test mode only]");
//   ,  lower duty (lit time per COM pair) [test mode only]");
//   p  beep test;
//   m  read light sensor (mV)");
//   b  Enable/Disable periodic light/brightness printout (in clock mode)");
//   s  WiFi: status");
//   a  WiFi: scan networks");
//   x  WiFi: DNS test");
//   r  WiFi: reconnect");
//   g  WiFi: show times");
//   y  WiFi: force NTP sync");
//   z  WiFi: break the clock (test y)");
//   c  return to normal clock mode");
//   ?  this list");
// 


#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "esp_sntp.h"
#include "esp_timer.h"
#include "soc/gpio_struct.h"
#include <ThreeWire.h>
#include <RtcDS1302.h>
#include "types.h"   // Define Pos and Btn structures to fix an error in original claude code

// ---------------- Pins ----------------
// Display pins match the HU-058 reference firmware. All must be GPIO < 32
// because the driver uses direct GPIO.out_w1ts/w1tc register writes.
constexpr int PIN_D1_CLK = 22, PIN_D1_DAT = 21;   // AiP33628 #1 -> hours
constexpr int PIN_D2_CLK = 19, PIN_D2_DAT = 18;   // AiP33628 #2 -> minutes
constexpr int PIN_RTC_DAT = 4, PIN_RTC_CLK = 16, PIN_RTC_RST = 17;
constexpr int PIN_BTN1 = 32, PIN_BTN2 = 33;       // to GND, internal pull-ups
constexpr int PIN_LIGHT = 34;                     // ADC1 pin (ADC2 is unusable with WiFi)
constexpr int PIN_BUZZER = 27;                    // standard push-pull output

// ---------------- Buzzer Definitions ----------------
constexpr uint16_t BEEP_HZ = 440;
constexpr uint16_t BEEP_MS = 100;
constexpr uint16_t PAUSE_MS = 50;

constexpr int BUZZER_OFF = HIGH;                  // idle level (silent)
constexpr int BUZZER_ON  = LOW;                   // level that sounds the buzzer

// ---------------- Light sensor thresholds ----------------
// Brighter room = LOWER voltage on D34.
constexpr int MV_BRIGHTEST_BELOW = 1200;   // reading under this -> brightest step
constexpr int MV_DIMMEST_FROM    = 3050;   // reading at or above this -> dimmest step

constexpr int NUM_BRIGHT_STEPS = 5;

constexpr int STEP_CONFIRM_SAMPLES = 5;   // a new step must persist for 5 samples (0.5 s) before it is applied
int g_step = 0;                           // current brightness step, 0 = dimmest
bool printLight = false;                  // 'b' command toggles on/off a periodic light/brightness printout
float g_ema = -1;  

// ======================================================================
//  AiP33628 panel driver
// ======================================================================
constexpr uint32_t CLK_MASK[2] = { 1UL << PIN_D1_CLK, 1UL << PIN_D2_CLK };
constexpr uint32_t DAT_MASK[2] = { 1UL << PIN_D1_DAT, 1UL << PIN_D2_DAT };

constexpr uint8_t COM_PAIR[4] = { 0x30, 0x0C, 0x03, 0xC0 };  // scan order
constexpr uint8_t IS_MIN = 0x0, IS_MAX = 0xD;  // global current: 0x0=2.5mA ... 0xF=40.4mA; 0xD = stock "normal"
constexpr uint8_t IS_MAX_WHITE = 0xA;   // starting guess for max white current; raise only after checking heat and supply current

volatile uint8_t  g_is = 0xA;                  // Initialize display-current setting
volatile uint16_t g_ss[2][4];                  // [driver][COM pair index] -> SEG bits

constexpr uint8_t SUBTICKS = 8;                          // timer ticks per COM pair (duty runs 1..8)
constexpr uint32_t SCAN_CYCLE_US = 2400;                 // one full scan of all 4 COM pairs (~415 Hz)
constexpr uint32_t TICK_US = SCAN_CYCLE_US / (4 * SUBTICKS);   // 75 us
volatile uint8_t g_duty = SUBTICKS;                 // 1..SUBTICKS = how many sub-ticks each COM pair stays lit (SUBTICKS = full)
                                                    // This is for PWM modulation of display brightness (in addition to using current).

static inline void IRAM_ATTR busyWait() {
  for (int i = 0; i < 10; i++) __asm__ __volatile__("nop");
}

// 30-bit frame, LSB first: SS[15:0], CS[7:0], IS[3:0], then two zero bits.
// DATA only changes while CLK is low. Latch = DATA rising edge while CLK is high.
// The chip wants IS[0] at bit 27 and IS[3] at bit 24, so reverse the 4 bits.
static inline uint8_t IRAM_ATTR reverse4(uint8_t v) {
  return ((v & 0x1) << 3) | ((v & 0x2) << 1) | ((v & 0x4) >> 1) | ((v & 0x8) >> 3);
}
static void IRAM_ATTR sendFrame(int drv, uint16_t ss, uint8_t cs, uint8_t is) {
  const uint32_t clk = CLK_MASK[drv], dat = DAT_MASK[drv];
  const uint32_t frame = (uint32_t)ss | ((uint32_t)cs << 16) | ((uint32_t)reverse4(is & 0xF) << 24);

  GPIO.out_w1tc = clk | dat;  busyWait();
  for (int i = 0; i < 30; i++) {
    if ((frame >> i) & 1) GPIO.out_w1ts = dat; else GPIO.out_w1tc = dat;
    busyWait();
    GPIO.out_w1ts = clk;  busyWait();                    // rising edge shifts bit in
    if (i < 29) { GPIO.out_w1tc = clk; busyWait(); }
  }
  GPIO.out_w1tc = dat;  busyWait();                      // CLK still high here
  GPIO.out_w1ts = dat;  busyWait();                      // DATA rising edge = latch
  GPIO.out_w1tc = dat;  busyWait();
  GPIO.out_w1tc = clk;  busyWait();
}


static volatile uint8_t g_phase = 0;                // 0 .. (4 * SUBTICKS - 1)

static void IRAM_ATTR scanStep() {                  // Display-update ISR
  uint8_t p = g_phase;
  g_phase = (p + 1 >= 4 * SUBTICKS) ? 0 : p + 1;
  uint8_t ci  = p / SUBTICKS;                       // which COM pair
  uint8_t sub = p % SUBTICKS;                       // position within its slot
  if (sub == 0) {                                   // slot starts: light this COM pair
    sendFrame(0, g_ss[0][ci], COM_PAIR[ci], g_is);
    sendFrame(1, g_ss[1][ci], COM_PAIR[ci], g_is);
  } else if (sub == g_duty) {                       // lit time is over: blank all COMs
    sendFrame(0, g_ss[0][ci], 0, g_is);
    sendFrame(1, g_ss[1][ci], 0, g_is);
  }
}

static hw_timer_t *scanTimer = nullptr;              // For the display-update timer-driven ISR
void ARDUINO_ISR_ATTR scanTickIsr() { scanStep(); }

void drvInit() {
  const int pins[4] = { PIN_D1_CLK, PIN_D1_DAT, PIN_D2_CLK, PIN_D2_DAT };
  for (int p : pins) pinMode(p, OUTPUT);
  GPIO.out_w1tc = CLK_MASK[0] | DAT_MASK[0] | CLK_MASK[1] | DAT_MASK[1];
  delay(10);                                          // chip ignores data right after power-up

  scanTimer = timerBegin(1000000);                  // 1 MHz timer clock
  timerAttachInterrupt(scanTimer, &scanTickIsr);
  timerAlarm(scanTimer, TICK_US, true, 0);          // fire every TICK_US microseconds, auto-reload
}

// ---- Panel map: digit 0..3 = hour tens, hour ones, minute tens, minute ones ----
constexpr Pos SEG_POS[7] = { {1,5},{1,4},{1,3},{1,2},{0,5},{0,4},{0,3} };   // LED positions in a digit: a b c d e f g
constexpr Pos ANNUN  = {1,1};                         // AM / colon / dash / degree lamp per block
constexpr Pos COLON2 = {0,1};                         // second colon dot (block 1 only)

static inline int comIndex(int digit, int side) {     // which COM_PAIR entry
  return (digit & 1) ? (side ? 1 : 2) : (side ? 3 : 0);
}

// Color bits: bit2 = red, bit1 = green, bit0 = blue. Each LED uses 3 SEG lines (blue, green, red).
enum : uint8_t { C_BLUE = 1, C_GREEN = 2, C_RED = 4, C_CYAN = 3, C_MAGENTA = 5, C_YELLOW = 6, C_WHITE = 7 };
constexpr uint8_t COLORS[] = { C_RED, C_GREEN, C_BLUE, C_YELLOW, C_CYAN, C_MAGENTA, C_WHITE };
constexpr int NUM_COLORS = sizeof(COLORS);
uint8_t colorIdx = 0;

// Rows follow the COLORS order. Columns are brightness steps 0 (dimmest) to NUM_BRIGHT_STEPS-1 (brightest).
// IS = driver current level (0x0 = 2.5 mA ... 0xF = 40.4 mA). DUTY = time slots ON out of SUBTICKS (8 = full).
constexpr uint8_t COLOR_IS[NUM_COLORS][NUM_BRIGHT_STEPS] = {
  { 0x0, 0x0, 0x3, 0x5, 0x8 },    // red
  { 0x0, 0x0, 0x2, 0x5, 0x7 },    // green
  { 0x0, 0x1, 0x5, 0x7, 0xB },    // blue
  { 0x0, 0x0, 0x2, 0x5, 0x8 },    // yellow  (2 chips lit)
  { 0x0, 0x0, 0x3, 0x5, 0x8 },    // cyan    (2 chips lit)
  { 0x0, 0x1, 0x3, 0x5, 0x7 },    // magenta (2 chips lit)
  { 0x0, 0x0, 0x2, 0x3, 0x7 },    // white   (3 chips lit)
};
constexpr uint8_t COLOR_DUTY[NUM_COLORS][NUM_BRIGHT_STEPS] = {
  { 1, 8, 8, 8, 8 },              // red
  { 1, 3, 4, 6, 8 },              // green
  { 1, 8, 8, 8, 8 },              // blue
  { 1, 4, 4, 5, 8 },              // yellow
  { 1, 4, 4, 5, 8 },              // cyan
  { 1, 4, 4, 5, 8 },              // magenta
  { 1, 4, 4, 5, 8 },              // white
};

void applyBrightness() {                  // load the current color's table entry for the current step
  g_is   = COLOR_IS[colorIdx][g_step];
  g_duty = COLOR_DUTY[colorIdx][g_step];
}

// LED bits to illuminate for digits 0 - 9:
const uint8_t SEG[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};  // bit0=a..bit6=g
const uint8_t BLANK = 0x00, DASH = 0x40;

// ---- Panel buffer helpers (build a frame, then commit it all at once) ----
static void lightRaw(uint16_t buf[2][4], int drv, int ci, int led, uint8_t color) {
  buf[drv][ci] |= (uint16_t)color << (3 * led - 2);   // LED n owns SEG 3n-2 .. 3n
}
static void lightPos(uint16_t buf[2][4], int digit, Pos p, uint8_t color) {
  lightRaw(buf, digit >> 1, comIndex(digit, p.side), p.led, color);
}
static void lightDigit(uint16_t buf[2][4], int digit, uint8_t segMask, uint8_t color) {
  for (int s = 0; s < 7; s++)
    if (segMask & (1 << s)) lightPos(buf, digit, SEG_POS[s], color);
}
static void commit(uint16_t buf[2][4]) {
  for (int d = 0; d < 2; d++)
    for (int c = 0; c < 4; c++) g_ss[d][c] = buf[d][c];   // 16-bit writes; brief mixing is harmless
}

void drawPanel(const uint8_t seg[4], bool colon, bool amLamp) {
  uint16_t buf[2][4] = {};
  const uint8_t c = COLORS[colorIdx];
  for (int d = 0; d < 4; d++) lightDigit(buf, d, seg[d], c);
  if (colon) { lightPos(buf, 1, ANNUN, c); lightPos(buf, 1, COLON2, c); }
  // if (amLamp) lightPos(buf, 0, ANNUN, c);   // *** k6jca - I don't like the AM annunciator, so I've disabled it
  commit(buf);
}

void showDashes() { uint8_t s[4] = {DASH, DASH, DASH, DASH}; drawPanel(s, false, false); }

// ==================================================================================
//  Serial-port invoked test patterns (same set as the reference panel-test firmware)
// ==================================================================================
bool     testMode = false;       // true = clock display and auto-brightness paused
bool     walking  = false;
int      walkStep = 0;
uint32_t lastWalk = 0;

void testLamp() {                // every LED, red
  uint16_t buf[2][4] = {};
  for (int d = 0; d < 2; d++)
    for (int c = 0; c < 4; c++)
      for (int led = 1; led <= 5; led++) lightRaw(buf, d, c, led, C_RED);
  commit(buf);
  // *** k6jca -- delete setting lamp intensity in the following 4 tests.  Instead, carry it over as pre-existing
  //g_is = 0x5;                  // low on purpose: all-on at high current overheats the drivers
}

void testTime() {                // 2:12 in the currently selected color, colon lit
  uint16_t buf[2][4] = {};
  const uint8_t c = COLORS[colorIdx];
  lightDigit(buf, 1, SEG[2], c);
  lightDigit(buf, 2, SEG[1], c);
  lightDigit(buf, 3, SEG[2], c);
  lightPos(buf, 0, ANNUN, c);                          // AM lamp
  lightPos(buf, 1, ANNUN, c); lightPos(buf, 1, COLON2, c);
  commit(buf);
}

void testColors() {              // 1 2 3 4 in red, green, blue, magenta
  uint16_t buf[2][4] = {};
  lightDigit(buf, 0, SEG[1], C_RED);
  lightDigit(buf, 1, SEG[2], C_GREEN);
  lightDigit(buf, 2, SEG[3], C_BLUE);
  lightDigit(buf, 3, SEG[4], C_MAGENTA);
  commit(buf);
  //g_is = 0xD;                    // reference uses 0xF here; raise with '+' if you want to see it
}

void testDash6() {               // "-6-" in blue (the stock week display)
  uint16_t buf[2][4] = {};
  lightDigit(buf, 1, DASH,   C_BLUE);
  lightDigit(buf, 2, SEG[6], C_BLUE);
  lightDigit(buf, 3, DASH,   C_BLUE);
  commit(buf);
  //g_is = 0xD;
}

char activeTest = 0;             // last test pattern shown: 'l', 't', 'd', '6', or 0 for none

void redrawTest() {              // repaint the active test pattern, e.g. after a color change
  switch (activeTest) {
    case 'l': testLamp();   break;
    case 't': testTime();   break;
    case 'd': testColors(); break;
    case '6': testDash6();  break;
    default: break;
  }
}

void walkOnce() {                // one LED position at a time, all three colors on
  uint16_t buf[2][4] = {};
  int n = walkStep % 40;
  int d = n / 20, ci = (n % 20) / 5, led = (n % 5) + 1;
  lightRaw(buf, d, ci, led, C_WHITE);
  commit(buf);
  Serial.printf("walk %2d: driver %d COM 0x%02X LED%d\n", n, d + 1, COM_PAIR[ci], led);
}

void printHelp() {
  Serial.println();
  Serial.println("Commands:");
  Serial.println("  l  lamp test, every LED red, IS 0x5");
  Serial.println("  t  2:12 AM in the current color");
  Serial.println("  d  1234 in red / green / blue / magenta");
  Serial.println("  6  week display -6- in blue");
  Serial.println("  w  toggle walk mode (one LED position per second)");
  Serial.println("  n  next walk step");
  Serial.println("  +  raise IS (brightness/current) [test mode only]");
  Serial.println("  -  lower IS (brightness/current) [test mode only]");
  Serial.println("  .  raise duty (lit time per COM pair) [test mode only]");
  Serial.println("  ,  lower duty (lit time per COM pair) [test mode only]");
  Serial.println("  p  beep test");
  Serial.println("  m  read light sensor (mV)");
  Serial.println("  b  Enable/Disable periodic light/brightness printout (in clock mode)");
  Serial.println("");
  Serial.println("  s  WiFi: status");
  Serial.println("  a  WiFi: scan networks");
  Serial.println("  x  WiFi: DNS test");
  Serial.println("  r  WiFi: reconnect");
  Serial.println("  g  WiFi: show times");
  Serial.println("  y  WiFi: force NTP sync");
  Serial.println("  z  WiFi: break the clock (test y)");
  Serial.println("  c  return to normal clock mode");
  Serial.println("  ?  this list");
}

void enterTest() { testMode = true; walking = false; activeTest = 0; }

void beep(uint16_t freqHz, uint16_t durationMs) {
  const uint32_t period = 1000000UL / freqHz;       // microseconds per cycle
  const uint32_t onTime = period / 2;
  const uint32_t offTime = period - onTime;
  const uint32_t cycles = (uint32_t)durationMs * freqHz / 1000;
  for (uint32_t i = 0; i < cycles; i++) {
    digitalWrite(PIN_BUZZER, BUZZER_ON);   delayMicroseconds(onTime);
    digitalWrite(PIN_BUZZER, BUZZER_OFF);  delayMicroseconds(offTime);
  }
  digitalWrite(PIN_BUZZER, BUZZER_OFF);             // always leave it silent
}

void beepbeep(uint16_t freqHz, uint16_t durationMs, uint16_t pauseMS) {   // two beeps
  beep(freqHz, durationMs);
  delay(pauseMS);
  beep(freqHz, durationMs);
}

void printWifiStatus(); void scanNetworks(); void testDns();
void printTimes(); void forceSync(); void breakTime(); void reconnectWifi();

void handleSerial() {
  unsigned long tempmv = 0;
  while (Serial.available()) {
    char c = Serial.read();
      //Serial.printf("got 0x%02X\n", (unsigned char)c); // for testing what character is actually being received
      switch (c) {
      case 'l': enterTest(); activeTest = 'l'; testLamp();   Serial.println("lamp test (all red)"); break;
      case 't': enterTest(); activeTest = 't'; testTime();   Serial.println("2:12 AM in current color"); break;
      case 'd': enterTest(); activeTest = 'd'; testColors(); Serial.println("1234 multicolor"); break;
      case '6': enterTest(); activeTest = '6'; testDash6();  Serial.println("-6- blue"); break;
      case 'm': 
        tempmv = analogReadMilliVolts(PIN_LIGHT);
        Serial.printf("light: %lu mV, brightness step %d of %d\n", tempmv, g_step + 1, NUM_BRIGHT_STEPS);
        break; 
      case 'b':
        printLight = !printLight;
        //Serial.printf("light/brightness printout %s\n", printLight ? "on (clock mode only)" : "off");
        Serial.printf("%.0f mV (smoothed), brightness-step %d/%d, duty %d/%d, IS %X\n", g_ema, g_step+1, NUM_BRIGHT_STEPS, g_duty, SUBTICKS, g_is);
        break;
      case 'w':
        testMode = true; walking = !walking; activeTest = 0; lastWalk = millis();
        Serial.printf("walk %s\n", walking ? "on" : "off");
        if (walking) walkOnce();
        break;
      case 'n': testMode = true; walking = false; activeTest = 0; walkStep++; walkOnce(); break;
      case '+':
      case '-':
        if (!testMode) { Serial.println("enter a test pattern first (l, t, d, 6, w)"); break; }
        if (c == '+' && g_is < 0xF) g_is++;
        if (c == '-' && g_is > 0)   g_is--;
        Serial.printf("IS 0x%X%s\n", g_is, g_is > IS_MAX ? "  (above stock normal - don't leave it here)" : "");
        break;
      case '.':
      case ',':
        if (!testMode) { Serial.println("enter a test pattern first (l, t, d, 6, w)"); break; }
        if (c == '.' && g_duty < SUBTICKS) g_duty++;
        if (c == ',' && g_duty > 1)        g_duty--;
        Serial.printf("duty %d of %d\n", g_duty, SUBTICKS);
        break;
      case 'p':
        Serial.println("beep beep");
        beepbeep(BEEP_HZ, BEEP_MS, PAUSE_MS);
        break;        
      case 's': printWifiStatus(); break;
      case 'a': scanNetworks();    break;
      case 'x': testDns();         break;
      case 'g': printTimes();      break;
      case 'y': forceSync();       break;
      case 'z': breakTime();       break;
      case 'r': reconnectWifi();   break;
      case 'c': testMode = false; walking = false; activeTest = 0; Serial.println("clock mode"); break;
      case '?': printHelp(); break;
      case ' ': printHelp(); break; //  *** added this, as space is easier to type than ?      
      default: break;                                  // ignore newlines etc.
    }
  }
  if (testMode && walking && millis() - lastWalk > 1000) {
    lastWalk = millis(); walkStep++; walkOnce();
  }
}

// ======================================================================
//  Clock logic
// ======================================================================
ThreeWire rtcWire(PIN_RTC_DAT, PIN_RTC_CLK, PIN_RTC_RST);
RtcDS1302<ThreeWire> rtc(rtcWire);
Preferences prefs;
WiFiManager wm;
char tzString[48] = "PST8PDT,M3.2.0,M11.1.0";           // POSIX TZ, editable in the portal
WiFiManagerParameter tzParam("tz", "POSIX timezone", tzString, 47);
enum : uint8_t { TF_LOCAL_12 = 0, TF_LOCAL_24 = 1, TF_UTC_24 = 2 }; // 3 time formats
constexpr uint8_t NUM_TIME_FORMATS = 3;
uint8_t timeFormat = TF_LOCAL_12;
void applyTimezone() { setenv("TZ", tzString, 1); tzset(); }

void writeRtcFromSystem() {                              // DS1302 holds UTC
  RtcDateTime dt; dt.InitWithEpoch32Time((uint32_t)time(nullptr));
  rtc.SetIsWriteProtected(false);
  rtc.SetDateTime(dt);
}

volatile uint32_t g_syncCount  = 0;
volatile uint32_t g_lastSyncMs = 0;

void onNtpSync(struct timeval *) {
  writeRtcFromSystem();
  g_lastSyncMs = millis();
  g_syncCount  = g_syncCount + 1;
}

void loadSystemTimeFromRtc() {
  RtcDateTime dt = rtc.GetDateTime();
  if (dt.Year() >= 2024) {
    timeval tv = { (time_t)dt.Unix32Time(), 0 };
    settimeofday(&tv, nullptr);
  }
}

void printWifiStatus() {  // for testing:  get WiFi status
  wl_status_t st = WiFi.status();
  Serial.printf("WiFi status code %d: %s\n", (int)st, st == WL_CONNECTED ? "connected" : "NOT connected");
  if (st != WL_CONNECTED) return;
  Serial.printf("  SSID: %s  channel %d  RSSI %d dBm\n", WiFi.SSID().c_str(), WiFi.channel(), WiFi.RSSI());
  Serial.printf("  IP %s  gateway %s  DNS %s\n", WiFi.localIP().toString().c_str(),
                WiFi.gatewayIP().toString().c_str(), WiFi.dnsIP().toString().c_str());
}

void scanNetworks() { // for testing:  look for available WiFi networks
  Serial.println("Scanning...");
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++)
    Serial.printf("  %2d: %-24s ch %2d  %d dBm\n", i + 1, WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i));
  Serial.printf("%d network(s) found\n", n);
  WiFi.scanDelete();
}

void testDns() {    // for testing: testing DNS
  IPAddress ip;
  if (WiFi.hostByName("pool.ntp.org", ip))
    Serial.printf("pool.ntp.org -> %s (DNS and internet path OK)\n", ip.toString().c_str());
  else
    Serial.println("DNS lookup FAILED (no internet, or WiFi down)");
}

void printTimes() {  // for testing:  print times received via internet
  char buf[32];
  time_t now = time(nullptr);
  struct tm tmv;

  gmtime_r(&now, &tmv);    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
  Serial.printf("System UTC : %s\n", buf);
  localtime_r(&now, &tmv); strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
  Serial.printf("System local: %s  (TZ %s)\n", buf, tzString);

  time_t r = (time_t)rtc.GetDateTime().Unix32Time();
  gmtime_r(&r, &tmv);      strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmv);
  Serial.printf("DS1302 UTC : %s  (RTC minus system: %ld s)\n", buf, (long)(r - now));

  if (g_syncCount == 0) Serial.println("NTP: no sync since boot");
  else Serial.printf("NTP: %lu sync(s) since boot, last %lu s ago\n",
                     (unsigned long)g_syncCount, (unsigned long)((millis() - g_lastSyncMs) / 1000));
}

void forceSync() {    // for testing:  Force NTP sync
  uint32_t before = g_syncCount;
  Serial.println("Requesting NTP sync...");
  configTzTime(tzString, "pool.ntp.org", "time.nist.gov");   // restarts SNTP
  for (int i = 0; i < 100 && g_syncCount == before; i++) delay(100);
  if (g_syncCount != before) Serial.println("Sync OK");
  else Serial.println("No sync within 10 s");
  printTimes();
}

void breakTime() {      // for testing:  delibrerately set wrong time
  timeval tv = { 1735732800, 0 };                  // 2025-01-01 12:00:00 UTC
  settimeofday(&tv, nullptr);
  writeRtcFromSystem();
  Serial.println("Clock deliberately set wrong (2025-01-01 12:00 UTC). Now try 'y'.");
}

void reconnectWifi() {    // for testing:  reconnect to WiFi
  Serial.println("Reconnecting...");
  WiFi.disconnect();
  delay(500);
  WiFi.reconnect();
  for (int i = 0; i < 100 && WiFi.status() != WL_CONNECTED; i++) delay(100);
  printWifiStatus();
}

void drawTime() {
  time_t nowT = time(nullptr);
  struct tm t;
  if (timeFormat == TF_UTC_24) gmtime_r(&nowT, &t);
  else                         localtime_r(&nowT, &t);
  if (t.tm_year + 1900 < 2024) { showDashes(); return; }   // time not set yet

  bool use12h = (timeFormat == TF_LOCAL_12);
  int h = t.tm_hour;
  bool am = t.tm_hour < 12;
  if (use12h) { h %= 12; if (h == 0) h = 12; }
  uint8_t s[4];
  s[0] = (use12h && h < 10) ? BLANK : SEG[h / 10];
  s[1] = SEG[h % 10];
  s[2] = SEG[t.tm_min / 10];
  s[3] = SEG[t.tm_min % 10];

  bool wifiUp = (WiFi.status() == WL_CONNECTED);
  bool colon  = wifiUp ? (t.tm_sec % 2 == 0)             // connected: blink once a second
                       : true;                           // no WiFi: stay solid on
  drawPanel(s, colon, use12h && am);                     // AM lamp only in local 12h mode
}

// ---------------- Settings ----------------
void loadSettings() {
  prefs.begin("clock", false);
  prefs.getString("tz", tzString, sizeof(tzString));
  timeFormat = prefs.getUChar("tfmt", TF_LOCAL_12) % NUM_TIME_FORMATS;
  colorIdx   = prefs.getUChar("color", 0) % NUM_COLORS;
}

void saveParamsCb() {
  strlcpy(tzString, tzParam.getValue(), sizeof(tzString));
  prefs.putString("tz", tzString);
  applyTimezone();
}

// ---------------- WiFi portal ----------------
void runPortal() {                                       // display keeps scanning while this blocks
  showDashes();
  wm.setConfigPortalTimeout(180);
  wm.startConfigPortal("ClockSetup");
  configTzTime(tzString, "pool.ntp.org", "time.nist.gov");
}

// ---------------- Buttons ----------------
Btn btn1 = {PIN_BTN1, false, 0, false}, btn2 = {PIN_BTN2, false, 0, false};
enum : uint8_t { EV_NONE = 0, EV_SHORT = 1, EV_LONG = 2 };

int pollBtn(Btn &b) {     // button polling -- identify if a button has been tapped or was held
  bool pressed = (digitalRead(b.pin) == LOW);
  uint32_t now = millis();
  if (pressed && !b.down) { b.down = true; b.t0 = now; b.longFired = false; }
  else if (pressed && b.down && !b.longFired && now - b.t0 > 3000) { b.longFired = true; return EV_LONG; }
  else if (!pressed && b.down) {
    b.down = false;
    if (!b.longFired && now - b.t0 > 30) return EV_SHORT;
  }
  return EV_NONE;
}

void handleButtons() {  // Actions based on button states.  Note that EV_SHORT is a tap on a button, EV_LONG is button held for at least 3 seconds.
  int e1 = pollBtn(btn1), e2 = pollBtn(btn2);
  // bottom button
  if (e1 == EV_SHORT) { timeFormat = (timeFormat + 1) % NUM_TIME_FORMATS; prefs.putUChar("tfmt", timeFormat); }
  if (e1 == EV_LONG)  {         // hold = WiFi setup
    beepbeep(BEEP_HZ, BEEP_MS, PAUSE_MS);
    runPortal();       
  }        
  // top button                    
  if (e2 == EV_SHORT) {
    colorIdx = (colorIdx + 1) % NUM_COLORS;
    if (testMode) {
      redrawTest();                       // test mode: repaint in the new color, keep the manual brightness
    } else {
      applyBrightness();                  // clock mode: new color's brightness first...
      drawTime();                         // ...then redraw right away so both change together
    }
    prefs.putUChar("color", colorIdx);    // flash write last, so it can't delay the visible change
  }
  if (e2 == EV_LONG)  {         // hold = temporarily forget WiFi & bring up ClockSetup network for 3 minutes.  Restore to original WiFi if unchanged
    beepbeep(BEEP_HZ, BEEP_MS, PAUSE_MS);
    wm.resetSettings(); 
    ESP.restart(); 
  }         
}

// ------------ Display Brightness Hysteresis Stuff ------------
// The upper ambient-light measurement limit is where the dimmest step begins, and at the lower limit is where the brightest step begins.
// Entering either extreme step happens exactly at its limit, with no margin. Leaving it requires the reading to move HYST_MV back inside. 
// The three interior boundaries get a HYST_MV dead band centered on each boundary (±(0.5*HYST_MV) mV).
constexpr float HYST_MV = 40.0f;          // total width of the dead band at each step boundary

// Voltage of the boundary between step b (dimmer) and step b+1 (brighter), b = 0 .. NUM_BRIGHT_STEPS-2
static float boundaryMv(int b) {
  return MV_DIMMEST_FROM - b * float(MV_DIMMEST_FROM - MV_BRIGHTEST_BELOW) / (NUM_BRIGHT_STEPS - 2);
}

// Voltage a RISING reading must reach to cross boundary b toward a dimmer step
static float towardDimmerMv(int b) {
  if (b == 0) return boundaryMv(b);                                 // entering the dimmest step: no hysteresis
  if (b == NUM_BRIGHT_STEPS - 2) return boundaryMv(b) + HYST_MV;    // leaving the brightest step: full margin
  return boundaryMv(b) + HYST_MV / 2;
}

// Voltage a FALLING reading must drop below to cross boundary b toward a brighter step
static float towardBrighterMv(int b) {
  if (b == 0) return boundaryMv(b) - HYST_MV;                       // leaving the dimmest step: full margin
  if (b == NUM_BRIGHT_STEPS - 2) return boundaryMv(b);              // entering the brightest step: no hysteresis
  return boundaryMv(b) - HYST_MV / 2;
}

static int stepWithHysteresis(int cur, float mv) {
  while (cur > 0 && mv >= towardDimmerMv(cur - 1)) cur--;                         // voltage rising: dimmer
  while (cur < NUM_BRIGHT_STEPS - 1 && mv < towardBrighterMv(cur)) cur++;        // voltage falling: brighter
  return cur;
}

// ---------------- Auto-brightness ----------------
void updateBrightness() {
  static uint32_t last = 0;
  static int pending = -1;
  static int pendingCount = 0;
  static bool first = true;
  uint32_t now = millis();
  if (now - last < 100) return;
  last = now;

  float mv = analogReadMilliVolts(PIN_LIGHT);
  g_ema = (g_ema < 0) ? mv : g_ema * 0.9f + mv * 0.1f;                     // smoothing

  // Step 0 is min brightness, top step at max brightness, the steps between split evenly between min and max
   int target;
   if (first) {                                                       // first sample has no history: use the plain thresholds
    if (g_ema < MV_BRIGHTEST_BELOW)    target = NUM_BRIGHT_STEPS - 1;
    else if (g_ema >= MV_DIMMEST_FROM) target = 0;
    else target = (NUM_BRIGHT_STEPS - 2) - (int)((g_ema - MV_BRIGHTEST_BELOW) * (NUM_BRIGHT_STEPS - 2) / (MV_DIMMEST_FROM - MV_BRIGHTEST_BELOW));
  } else {
    target = stepWithHysteresis(g_step, g_ema);                        // later samples depend on the step currently applied
  }

  if (first) {                                                       // apply immediately at startup
    g_step = target; first = false; pendingCount = 0;
  } else if (target == g_step) {
    pendingCount = 0;
  } else {                                                           // change only after it persists
    if (target == pending) pendingCount++; else { pending = target; pendingCount = 1; }
    if (pendingCount >= STEP_CONFIRM_SAMPLES) { g_step = target; pendingCount = 0; }
  }

  applyBrightness();

  // for testing ambient light level versus display brightness. Print every 2 seconds
  static uint32_t lastPrint = 0;
  if (printLight && now - lastPrint >= 2000) {     // print every 2 seconds
    lastPrint = now;
    Serial.printf("%.0f mV (smoothed), brightness-step %d/%d, duty %d/%d, IS %X\n", g_ema, g_step+1, NUM_BRIGHT_STEPS, g_duty, SUBTICKS, g_is);
    //Serial.printf("%.0f mV step %d/%d duty %d/%d IS %X\n", g_ema, g_step, NUM_BRIGHT_STEPS - 1, g_duty, SUBTICKS, g_is);
    //Serial.printf("light: %.0f mV (smoothed %.0f), brightness step %d (0-%d), IS 0x%X\n",
    //              mv, g_ema, g_step, NUM_BRIGHT_STEPS - 1, g_is);
  }
}

// ---------------- Arduino entry points ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN1, INPUT_PULLUP);
  pinMode(PIN_BTN2, INPUT_PULLUP);
  analogSetPinAttenuation(PIN_LIGHT, ADC_11db);

  digitalWrite(PIN_BUZZER, BUZZER_OFF);             // set the level first so the pin never glitches
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_OFF);

  loadSettings();
  applyTimezone();
  drvInit();
  showDashes();

  rtc.Begin();
  if (!rtc.GetIsRunning()) rtc.SetIsRunning(true);
  loadSystemTimeFromRtc();

  Serial.println("Internet clock - serial test commands available");
  printHelp();

  wm.addParameter(&tzParam);
  wm.setSaveParamsCallback(saveParamsCb);
  wm.setConnectTimeout(20);
  wm.setConfigPortalTimeout(180);
  WiFi.setAutoReconnect(true);
  wm.autoConnect("ClockSetup");

  sntp_set_time_sync_notification_cb(onNtpSync);
  sntp_set_sync_interval(6UL * 3600UL * 1000UL);
  configTzTime(tzString, "pool.ntp.org", "time.nist.gov");
}

void loop() {
  static uint32_t lastDraw = 0;
  handleSerial();
  handleButtons();
  if (!testMode) {                                       // normal clock operation
    updateBrightness();
    if (millis() - lastDraw >= 250) { lastDraw = millis(); drawTime(); }
  }
}