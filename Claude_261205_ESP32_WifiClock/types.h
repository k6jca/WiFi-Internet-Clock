#pragma once
#include <stdint.h>

struct Pos { uint8_t side, led; };   // side 0 = low COM of pair, 1 = high COM

struct Btn { uint8_t pin; bool down; uint32_t t0; bool longFired; };