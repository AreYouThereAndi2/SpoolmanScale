#pragma once

#include <stdint.h>

#include "dht11_rules.h"

// An optional DHT11 on D4 for the room climate, passed on to the scale over
// the cable (wire.h). Nothing turns it on: a sensor that answers is used.
void dht11Begin();
// From loop(), every pass. Never waits for the sensor.
void dht11Loop();
// The last good reading. False without a sensor, or when it has been silent
// for a few minutes.
bool dht11Latest(Dht11Reading* out);
