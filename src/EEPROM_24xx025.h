/*****************************************************
 *  EEPROM_24AA025 Library
 *  Drop-in style API compatible with the Arduino EEPROM library.
 *  Provides read/write/update/get/put helpers and access to the
 *  on-chip UID/EUI-48 block.
 *****************************************************/

#pragma once

#include <Arduino.h>
#include <Wire.h>

#if defined(BUFFER_LENGTH)
#define EEPROM24_WIRE_BUFFER_LENGTH BUFFER_LENGTH
#elif defined(I2C_BUFFER_LENGTH)
#define EEPROM24_WIRE_BUFFER_LENGTH I2C_BUFFER_LENGTH
#else
#define EEPROM24_WIRE_BUFFER_LENGTH 32
#endif

class EEPROM_24xx025 {
public:
    explicit EEPROM_24xx025(uint8_t deviceAddress = 0x50);

    class ByteRef {
    public:
        ByteRef(EEPROM_24xx025 &parent, int address) : _parent(parent), _address(address) {}
        operator uint8_t() const { return _parent.read(_address); }
        ByteRef &operator=(uint8_t value) {
            _parent.write(_address, value);
            return *this;
        }
        ByteRef &operator=(const ByteRef &ref) {
            return *this = static_cast<uint8_t>(ref);
        }

    private:
        EEPROM_24xx025 &_parent;
        int _address;
    };

    bool begin(TwoWire &wirePort = Wire);
    uint16_t length() const { return kSize; }

    ByteRef operator[](int address) { return ByteRef(*this, address); }
    uint8_t operator[](int address) const { return const_cast<EEPROM_24xx025*>(this)->read(address); }

    uint8_t read(int address) const;
    void read(int address, uint8_t *buffer, size_t length) const;

    void write(int address, uint8_t value);
    void write(int address, const uint8_t *buffer, size_t length);

    void update(int address, uint8_t value);
    void update(int address, const uint8_t *buffer, size_t length);

    void erase(uint8_t value = 0xFF);

    template <typename T>
    T &get(int address, T &t) {
        read(address, reinterpret_cast<uint8_t *>(&t), sizeof(T));
        return t;
    }

    template <typename T>
    const T &put(int address, const T &t) {
        update(address, reinterpret_cast<const uint8_t *>(&t), sizeof(T));
        return t;
    }

    bool readUid(uint8_t *buffer, size_t length = kUidLength);
    uint64_t uid();

private:
    bool validAddress(int address, size_t length = 1) const;
    bool readChunk(int address, uint8_t *buffer, size_t length) const;
    bool writeChunk(int address, const uint8_t *buffer, size_t length);
    size_t chunkSize(int address, size_t requested) const;

    TwoWire *_wire;
    uint8_t _deviceAddress;

    static const uint16_t kSize = 256;       // 2 Kbit device
    static const uint8_t kPageSize = 16;
    static const uint8_t kUidStart = 0xFA;   // UID/EUI-48 is stored at 0xFA-0xFF
    static const uint8_t kUidLength = 6;
    static const uint8_t kWireBufferLength = EEPROM24_WIRE_BUFFER_LENGTH;
};

#undef EEPROM24_WIRE_BUFFER_LENGTH
