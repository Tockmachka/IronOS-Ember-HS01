// Ember for the FNIRSI HS-01: a two-button interface for a 128x32 OLED.
// The logic and drawing only talk to the hardware through Port, so they also run on a computer.
#pragma once
#include <stdint.h>

namespace Ember {
// Saved values. All temperatures are in Celsius.
enum Opt : uint8_t {
  oTarget, oBoost, oSleepTemp, oStep, oLimit, oFahrenheit, oLeftHand, oBright, // map onto IronOS settings
  oLang, oP1, oP2, oP3, oPreset, oSleepMin, oOffMin, oBoostSec, oView, oPd, oTip,
  oCal, // 3 points for each of 4 tips
  oTotHours = oCal + 12, oTotSec, oTotWh, oTotCWh,
  oAuto, oSag, // new ones go last: the order is the layout in flash
  oCount
};

namespace Port {
uint32_t ms();
bool     leftDown();
bool     rightDown();
uint16_t tipC();
bool     tipOut();
uint16_t voltsX10();
uint16_t wattsX10();
uint32_t movedAt(); // ms of the last pulse of the motion switch, 0: none yet
bool     runaway(); // IronOS thermal runaway counter tripped (and is cleared)
void     target(uint16_t celsius);
void     requestPd(uint8_t volts);
void     show(const uint8_t *fb, bool leftHanded, uint8_t brightness, bool on);
uint16_t get(uint8_t opt);
void     set(uint8_t opt, uint16_t value);
void     save();
bool     factoryReset();
} // namespace Port

enum class Mode : uint8_t { Boot, Standby, Work, Boost, Sleep, Menu, Edit, Calib, CalDone, Reset, Stats, Service, About, NoTip, LowV, HighV, Over, NoHeat, Stuck };

void     start(bool firstStart);
void     frame(); // every 40 ms
Mode     mode();
bool     heaterAllowed();                 // false when the interface stopped running
int32_t  correctTempCx10(int32_t cx10);   // the user's three-point calibration
// Power limit for a weak charger; seq changes with every PWM frame, loadX10 is 0 when the heater was off
int32_t  sagLimit(int32_t limitX10, uint32_t seq, uint16_t idleX10, uint16_t loadX10);
extern uint8_t fb[128 * 4];               // OLED pages
} // namespace Ember
