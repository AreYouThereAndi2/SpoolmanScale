#pragma once

// ============================================================
//  API KEYS
//
//  Up to 10 keys, each with a name and scopes: "print" (status,
//  reading the rolls, every print endpoint) and "admin"
//  (everything). The secret is 32 random characters, shown once
//  when the key is made; NVS keeps only its SHA-256. No key at
//  all: the bridge is open, as v0.1.0 was without a key. While
//  keys exist, at least one is admin, so nobody locks the
//  settings away for good.
// ============================================================

#include <Arduino.h>
#include <ArduinoJson.h>

#define KEYS_MAX      10
#define SCOPE_PRINT   0x01
#define SCOPE_ADMIN   0x02

void keysBegin();     // loads, and turns a v0.1.0 api_key into "Standard"
void keysLoop();      // writes "last used" times now and then
int  keysCount();

// 0 when the presented key (may be empty) may do what scope needs; 401 for
// a missing or wrong key, 403 for a key without the scope.
int keysCheck(const String& presented, uint8_t scope);

void keysListJson(JsonArray out);
// Creates a key; on success fills "out" including "key" (the secret).
// Returns 0 or an HTTP status with error set.
int keysCreate(JsonObjectConst in, JsonObject out, const char** error);
int keysUpdate(const char* id, JsonObjectConst in, JsonObject out, const char** error);
int keysDelete(const char* id, const char** error);

// /api/settings "api_key" of v0.1.0: sets the secret of the key
// "Standard" (admin), creating it; "" deletes that key.
int keysSetLegacy(const String& secret);
