// pump.h - manual pump relay (ON/OFF from the dashboard only).
//
// pumpInit() must run at the very start of setup(), like heaterInit().
// Only the UI task calls pumpSet(); any task may call pumpIsOn().
// The state is not stored: the pump is always OFF after a reboot.
#pragma once

void pumpInit();
void pumpSet(bool on);
bool pumpIsOn();
