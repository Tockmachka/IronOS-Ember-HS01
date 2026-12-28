#include "BSP.h"
#include "BSP_Power.h"
#include "FreeRTOS.h"
#include "Settings.h"
#include "Setup.h"
#include "configuration.h"
#include "task.h"

// The CH224K gives no status, so try 20, 15, 12 and 9 V until VBUS agrees with the request
static const uint8_t  CH224KLevels[]      = {20, 15, 12, 9};
static uint8_t        CH224KLevel         = 0;
static bool           CH224KSettled       = false;
static TickType_t     CH224KRequestedTick = 0;
static const uint16_t CH224KSettleTicks   = TICKS_SECOND;

bool CH224KVoltageSettled() { return CH224KSettled; }

void power_check() {
  if (CH224KSettled) {
    return;
  }
  const TickType_t now = xTaskGetTickCount();
  if (now - CH224KRequestedTick < CH224KSettleTicks) {
    return;
  }
  const uint16_t requestedX10 = CH224KLevels[CH224KLevel] * 10;
  const uint16_t inputX10     = getInputVoltageX10(getSettingValue(SettingsOptions::VoltageDiv), 1);
  // Accept the voltage if VBUS is within 15% of the request
  if (inputX10 * 100 >= requestedX10 * 85 || CH224KLevel == sizeof(CH224KLevels) - 1) {
    CH224KSettled = true;
    return;
  }
  CH224KLevel++;
  setCH224KVoltage(CH224KLevels[CH224KLevel]);
  CH224KRequestedTick = now;
}

#ifdef EMBER_UI
// Start the search from the voltage chosen in the menu; lower levels are still tried if it is refused
void ch224kRequest(uint8_t volts) {
  uint8_t level = 0;
  while (level < sizeof(CH224KLevels) - 1 && CH224KLevels[level] > volts) {
    level++;
  }
  if (level == CH224KLevel) {
    return;
  }
  CH224KLevel = level;
  setCH224KVoltage(CH224KLevels[level]);
  CH224KSettled       = false;
  CH224KRequestedTick = xTaskGetTickCount();
}
#endif

// The CH224K does the PD negotiation, so IronOS sees a DC input
bool getIsPoweredByDCIN() { return true; }
