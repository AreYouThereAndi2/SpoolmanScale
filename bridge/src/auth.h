#pragma once

// ============================================================
//  ADMIN PASSWORD
//
//  One password for people: the browser asks for it (HTTP Basic,
//  realm "Druckbruecke") and its password manager can keep it.
//  It counts as an admin key. NVS keeps a salted, iterated
//  SHA-256 only. Wrong passwords lock further tries out for 1 s,
//  doubling up to 30 s, without holding up the loop; the browser
//  that is already signed in keeps working meanwhile.
// ============================================================

#include <Arduino.h>

void authBegin();
bool authHasPassword();

// 0 when the "Authorization" header carries the password, 401 when it is
// missing or wrong, 429 while wrong tries are locked out.
int authCheckBasic(const String& header, const String& from);
// The same for a password typed into a form ("current" of a change).
int authCheckPassword(const char* pw, const String& from);
// Seconds until the next try counts, for Retry-After.
uint32_t authRetryAfter();

// pw must be passwordValid(). False when NVS refused it.
bool authSetPassword(const char* pw);
void authClearPassword();
