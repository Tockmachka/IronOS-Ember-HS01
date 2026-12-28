// Ember on real HS-01 hardware: connects EmberCore to IronOS.
#include "configuration.h"
#ifdef EMBER_UI
#include "BSP.h"
#include "Buttons.hpp"
#include "EmberCore.hpp"
#include "FreeRTOS.h"
#include "OLED.hpp"
#include "Settings.h"
#include "TipThermoModel.h"
#include "history.hpp"
#include "main.hpp"
#include "power.hpp"
#include "task.h"

extern TickType_t lastMovementTime;
extern uint8_t    heaterThermalRunawayCounter; // Threads/PIDThread.cpp
void              ch224kRequest(uint8_t volts); // BSP/HS01/Power.cpp

void getADCLoad(uint32_t &seq, uint16_t &load, uint16_t &idle); // BSP/HS01/Setup.cpp

// Called by the PID thread with the limit IronOS arrived at
int32_t emberPowerLimit(int32_t limitX10) {
  uint32_t seq;
  uint16_t load, idle;
  getADCLoad(seq, load, idle);
  const uint16_t div = getSettingValue(SettingsOptions::VoltageDiv);
  return Ember::sagLimit(limitX10, seq, idle * 4u / div, load * 4u / div);
}

namespace Ember {
namespace Port {
static const SettingsOptions shared[] = {SolderingTemp, BoostTemp, SleepTemp, TempChangeShortStep, PowerLimit, TemperatureInF, OrientationMode};

uint32_t ms() { return xTaskGetTickCount() * portTICK_PERIOD_MS; }
bool     leftDown() { return getButtonA(); }
bool     rightDown() { return getButtonB(); }
uint16_t tipC() {
  const int32_t t = TipThermoModel::getTipInC();
  return t < 0 ? 0 : t > 999 ? 999 : t;
}
bool     tipOut() { return isTipDisconnected(); }
uint16_t voltsX10() { return getInputVoltageX10(getSettingValue(SettingsOptions::VoltageDiv), 0); }
uint16_t wattsX10() { return x10WattHistory.average(); }
uint32_t movedAt() { return lastMovementTime * portTICK_PERIOD_MS; }
bool     runaway() {
  if (heaterThermalRunawayCounter <= 8) {
    return false;
  }
  heaterThermalRunawayCounter = 0;
  return true;
}
void target(uint16_t celsius) { currentTempTargetDegC = celsius; }
void requestPd(uint8_t volts) { ch224kRequest(volts); }
void show(const uint8_t *fb, bool leftHanded, uint8_t brightness, bool on) {
  static bool    hand  = false;
  static uint8_t level = 0;
  if (hand != leftHanded) {
    hand = leftHanded;
    OLED::setRotation(leftHanded);
  }
  if (level != brightness) {
    level = brightness;
    OLED::setBrightness(1 + (brightness - 1) * 25);
  }
  OLED::setDisplayState(on ? OLED::DisplayState::ON : OLED::DisplayState::OFF);
  OLED::drawArea(0, 0, 128, 32, fb);
  OLED::refresh();
}
uint16_t get(uint8_t o) {
  if (o == oBright) {
    return (getSettingValue(SettingsOptions::OLEDBrightness) - 1) / 25 + 1;
  }
  if (o < oBright) {
    return getSettingValue(shared[o]);  
  }
  return getSettingValue((SettingsOptions)(SettingsOptions::EmberFirst + o - oLang));
}
void set(uint8_t o, uint16_t v) {
  if (o == oBright) {
    setSettingValue(SettingsOptions::OLEDBrightness, 1 + (v - 1) * 25);
  } else if (o < oBright) {
    setSettingValue(shared[o], v);
  } else {
    setSettingValue((SettingsOptions)(SettingsOptions::EmberFirst + o - oLang), v);
  }
}
void save() { saveSettings(); }
bool factoryReset() {
  resetSettings();
  return true;
}
} // namespace Port
} // namespace Ember

extern bool settingsWereReset;

// Replaces the IronOS interface thread
void emberGuiTask() {
  OLED::initialize();
  getTipRawTemp(1); // reset filter
  setSettingValue(SettingsOptions::Sensitivity, 7); // the motion switch is what wakes the iron
  Ember::start(settingsWereReset);
  TickType_t at = xTaskGetTickCount();
  for (;;) {
    Ember::frame();
    resetWatchdog();
    vTaskDelayUntil(&at, TICKS_100MS * 4 / 10);
  }
}
#endif
