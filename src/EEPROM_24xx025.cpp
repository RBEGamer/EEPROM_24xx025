#include "EEPROM_24xx025.h"

EEPROM_24xx025::EEPROM_24xx025(uint8_t deviceAddress)
    : _wire(nullptr), _deviceAddress(deviceAddress) {}

bool EEPROM_24xx025::begin(TwoWire &wirePort) {
    _wire = &wirePort;
    _wire->begin();
    return true;
}

bool EEPROM_24xx025::validAddress(int address, size_t length) const {
    if (address < 0) {
        return false;
    }
    size_t end = static_cast<size_t>(address) + length;
    return end <= kSize;
}

uint8_t EEPROM_24xx025::read(int address) const {
  uint8_t value = 0;
  read(address, &value, 1);
  return value;
}

void EEPROM_24xx025::read(int address, uint8_t *buffer, size_t length) const {
  if (!_wire || !buffer || length == 0 || !validAddress(address, length)) {
    return;
  }

    size_t remaining = length;
    size_t offset = 0;
    int current = address;

    while (remaining) {
        size_t chunk = remaining;
        if (chunk > kWireBufferLength) {
            chunk = kWireBufferLength;
        }
        size_t maxAhead = kSize - current;
        if (chunk > maxAhead) {
            chunk = maxAhead;
        }

        if (!readChunk(current, buffer + offset, chunk)) {
            return;
        }

        current += static_cast<int>(chunk);
        offset += chunk;
        remaining -= chunk;
    }
}

void EEPROM_24xx025::write(int address, uint8_t value) {
    write(address, &value, 1);
}

void EEPROM_24xx025::write(int address, const uint8_t *buffer, size_t length) {
    if (!_wire || !buffer || length == 0 || !validAddress(address, length)) {
        return;
    }

    size_t remaining = length;
    size_t offset = 0;
    int current = address;

    while (remaining) {
        size_t chunk = chunkSize(current, remaining);
        if (!writeChunk(current, buffer + offset, chunk)) {
            return;
        }

        current += static_cast<int>(chunk);
        offset += chunk;
        remaining -= chunk;
    }
}

void EEPROM_24xx025::update(int address, uint8_t value) {
    if (read(address) != value) {
        write(address, value);
    }
}

void EEPROM_24xx025::update(int address, const uint8_t *buffer, size_t length) {
    if (!_wire || !buffer || length == 0 || !validAddress(address, length)) {
        return;
    }

    size_t remaining = length;
    size_t offset = 0;
    int current = address;
    uint8_t compare[kPageSize];

    while (remaining) {
        size_t chunk = chunkSize(current, remaining);
        if (!readChunk(current, compare, chunk)) {
            return;
        }

        bool different = false;
        for (size_t i = 0; i < chunk; ++i) {
            if (compare[i] != buffer[offset + i]) {
                different = true;
                break;
            }
        }

        if (different) {
            if (!writeChunk(current, buffer + offset, chunk)) {
                return;
            }
        }

        current += static_cast<int>(chunk);
        offset += chunk;
        remaining -= chunk;
    }
}

void EEPROM_24xx025::erase(uint8_t value) {
    uint8_t page[kPageSize];
    for (uint8_t i = 0; i < kPageSize; ++i) {
        page[i] = value;
    }

    for (int address = 0; address < static_cast<int>(kSize); address += kPageSize) {
        size_t chunk = kPageSize;
        if (address + static_cast<int>(chunk) > static_cast<int>(kSize)) {
            chunk = kSize - address;
        }
        update(address, page, chunk);
    }
}

bool EEPROM_24xx025::readUid(uint8_t *buffer, size_t length) {
    if (!buffer || length == 0) {
        return false;
    }
    if (length > kUidLength) {
        length = kUidLength;
    }
    return readChunk(kUidStart, buffer, length);
}

uint64_t EEPROM_24xx025::uid() {
    uint8_t data[kUidLength];
    if (!readUid(data, kUidLength)) {
        return 0;
    }

    uint64_t value = 0;
    for (uint8_t i = 0; i < kUidLength; ++i) {
        value <<= 8;
        value |= data[i];
    }
    return value;
}

bool EEPROM_24xx025::readChunk(int address, uint8_t *buffer, size_t length) const {
    if (!_wire || !buffer || length == 0) {
        return false;
    }

    _wire->beginTransmission(_deviceAddress);
    _wire->write(static_cast<uint8_t>(address));
    if (_wire->endTransmission(false) != 0) {
        return false;
    }

    size_t received = _wire->requestFrom(static_cast<int>(_deviceAddress), static_cast<int>(length));
    if (received != length) {
        return false;
    }

    for (size_t i = 0; i < length; ++i) {
        buffer[i] = _wire->read();
    }
    return true;
}

bool EEPROM_24xx025::writeChunk(int address, const uint8_t *buffer, size_t length) {
    if (!_wire || !buffer || length == 0) {
        return false;
    }

    _wire->beginTransmission(_deviceAddress);
    _wire->write(static_cast<uint8_t>(address));
    _wire->write(buffer, length);
    if (_wire->endTransmission() != 0) {
        return false;
    }

    delay(5); // Device needs up to 5ms to finish the internal write cycle
    return true;
}

size_t EEPROM_24xx025::chunkSize(int address, size_t requested) const {
    size_t pageSpace = kPageSize - (address % kPageSize);
    size_t wireSpace = kWireBufferLength > 1 ? kWireBufferLength - 1 : 1; // leave room for address byte
    size_t chunk = requested;

    if (chunk > pageSpace) {
        chunk = pageSpace;
    }
    if (chunk > wireSpace) {
        chunk = wireSpace;
    }

    size_t remaining = kSize - address;
    if (chunk > remaining) {
        chunk = remaining;
    }
    return chunk;
}
