# EEPROM_24AA025

Arduino-style EEPROM wrapper for the Microchip 24AA025UID I2C EEPROM. The API mirrors the stock `EEPROM` class (`read`, `write`, `update`, `get`, `put`) and adds helpers for erasing the chip and reading the on-chip UID/EUI-48.

## Features
- Compatible function names with the built-in Arduino `EEPROM` library
- Page-aware writes with automatic chunking for the 16-byte page size
- `update` avoids unnecessary writes to reduce wear
- `get`/`put` to store structs and other POD types
- `erase` helper to fill the device with a value (defaults to `0xFF`)
- UID/EUI-48 access via `readUid` or `uid()`

## Usage
```cpp
#include <EEPROM24AA025UID.h>

EEPROM24AA025UID EEPROM24; // default address 0x50

struct Config { uint8_t version; uint32_t counter; float gain; };

void setup() {
  Serial.begin(115200);
  EEPROM24.begin();           // starts Wire and remembers the bus

  Config cfg{1, 0, 1.23f};
  EEPROM24.put(0, cfg);       // write struct

  Config loaded;
  EEPROM24.get(0, loaded);    // read struct back

  uint8_t value = EEPROM24.read(32);
  EEPROM24.update(32, value + 1); // only writes if changed

  uint8_t uid[6];
  EEPROM24.readUid(uid);      // reads the EUI-48/UID block at 0xFA-0xFF
}
```

See `examples/BasicUsage/BasicUsage.ino` for a complete sketch.
