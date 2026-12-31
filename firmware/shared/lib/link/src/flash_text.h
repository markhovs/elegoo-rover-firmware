#pragma once

// Fixed text that stays in the Uno's flash instead of filling its RAM.
#ifdef __AVR__
#include <avr/pgmspace.h>
#define ROVER_TEXT(text) PSTR(text)
#else
#define ROVER_TEXT(text) (text)
#define pgm_read_byte(address) (*(address))
#endif
