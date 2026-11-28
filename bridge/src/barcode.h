#pragma once

// ============================================================
//  1D BARCODES: Code 128 and EAN-13
//
//  Both come out as modules (one bit each, 1 = bar, MSB first),
//  without quiet zones. Plain C++, no Arduino.
// ============================================================

#include <stddef.h>
#include <stdint.h>

#define CODE128_MAX_DATA 64
// Start, two symbols per character at worst (a switch), check, stop.
#define BARCODE_MAX_MODULES ((CODE128_MAX_DATA * 2 + 2) * 11 + 13)

// Code 128 from printable ASCII (32..126), switching between set B and set
// C for runs of digits. Returns the number of modules, 0 for data it cannot
// encode (empty, too long, other characters).
int code128Encode(const char* data, uint8_t* modules, size_t cap);

// EAN-13 from 12 digits (the check digit is added) or 13 (the check digit
// must be right). Returns 95, or 0. digits13 (14 bytes) gets all 13 digits.
int ean13Encode(const char* data, uint8_t* modules, size_t cap, char* digits13);

// The check digit for the first 12 digits.
int ean13Check(const char* digits12);
