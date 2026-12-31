#pragma once

#include <stddef.h>
#include <stdint.h>

#include "services/ble_service.h"

// ============================================================
//  THE CABLE TO THE PRINT BRIDGE
//
//  Three wires from the debug socket (GPIO43/44, GND) to a print
//  bridge in the same housing; shared/wire_frame.h has the frames.
//  Nothing turns it on: a bridge that says hello is used, and
//  services/print_bridge.cpp then sends its requests here instead
//  of over the WLAN. The bridge also passes on a DHT11's readings
//  (hardware/climate_sensor.h), shows the status light and plays
//  the sounds (app/status_light.h).
// ============================================================

// The address that stands for the cable where one is asked for. A bridge
// with this host is never looked for on the network.
#define BRIDGE_WIRE_HOST "kabel"

// From the loop, every pass: opens the port once the scanner leaves its pins
// free, takes the hellos, sends the light. Never blocks.
void bridgeWireLoop();
// A bridge has said hello lately. A print keeps it silent for up to half a
// minute, so a pulled cable takes a while to show.
bool bridgeWireUp();
// Its firmware version, "" when it is not there.
const char* bridgeWireVersion();

// What the light shows, sent on the next pass (a WireLight, the brightness of
// a channel, and how far a 3D print is).
void bridgeWireLight(uint8_t state, uint8_t level, uint8_t percent);
// A sound for the buzzer on the bridge (a SoundId and a SoundVolume). Sent
// once on the next pass, or dropped when the port is busy for too long.
void bridgeWireSound(uint8_t id, uint8_t volume);

// Nothing of the request reached the bridge: it may go another way.
#define BRIDGE_WIRE_NOT_SENT  -2
#define BRIDGE_WIRE_BROKE_OFF -3
#define BRIDGE_WIRE_NO_ANSWER -4

// One request with its answer, on any task: the port has a lock. Returns the
// HTTP status or one of the above. sent, when given, follows the body.
int bridgeWireRequest(const char* method, const char* path, const char* headers,
                      const uint8_t* body, size_t len, uint32_t wait_ms,
                      char* out, size_t out_n, volatile size_t* sent, BleProgressFn progress);
