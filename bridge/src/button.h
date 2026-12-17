#pragma once

// ============================================================
//  BOOT BUTTON: FORGOTTEN PASSWORD
//
//  Holding the DevKit's BOOT button (GPIO0) for 10 s deletes every
//  API key and the admin password; WLAN, printer, rolls and the
//  hostname stay. The blue LED (GPIO2) blinks fast while it counts
//  and stays on for 2 s when it is done, then the bridge restarts.
//  Letting go earlier changes nothing.
//
//  GPIO0 is a strapping pin: held while the board powers up or
//  resets, the chip starts its flash loader instead of this
//  firmware. So press it once the bridge is running. It is only
//  ever read here (input with pull-up), never driven.
// ============================================================

void buttonBegin();
void buttonLoop();
