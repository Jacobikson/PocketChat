#pragma once
#include <Arduino.h>
struct SPIClass { SPIClass(int = 0) {} void begin(int = -1, int = -1, int = -1, int = -1) {} };
extern SPIClass SPI;
