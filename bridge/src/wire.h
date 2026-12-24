#pragma once

// The cable to the scale (shared/wire_frame.h): RX2 and TX2 of this board,
// crossed over to the scale's debug socket. The scale sends its prints and
// the state of the light, and gets the room climate. No API key: whoever can
// solder to the board owns it.
void wireBegin();
void wireLoop();
