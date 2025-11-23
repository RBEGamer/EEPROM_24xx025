/*
  Basic usage of the EEPROM_24AA025 library.
  Demonstrates write/read, struct put/get, erase, and UID retrieval.
*/

#include <EEPROM_24xx025.h>

// Default address for 24AA025UID devices is 0x50
EEPROM_24xx025 EEPROM24;

struct Config {
    uint8_t version;
    uint32_t bootCount;
    float scale;
};

void printUid() {
    uint8_t uid[6];
    if (EEPROM24.readUid(uid)) {
        Serial.print("UID/EUI-48: ");
        for (uint8_t i = 0; i < 6; ++i) {
            if (uid[i] < 0x10) {
                Serial.print('0');
            }
            Serial.print(uid[i], HEX);
            if (i < 5) {
                Serial.print(':');
            }
        }
        Serial.println();
    }
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {}

    EEPROM24.begin();

    // Put a struct into EEPROM and read it back
    Config config;
    config.version = 1;
    config.bootCount = EEPROM24.read(10); // reuse a byte as a simple counter
    config.bootCount++;
    config.scale = 2.5f;
    EEPROM24.write(10, static_cast<uint8_t>(config.bootCount));
    EEPROM24.put(0, config);

    Config stored;
    EEPROM24.get(0, stored);

    Serial.print("Boot count: ");
    Serial.println(stored.bootCount);
    Serial.print("Scale: ");
    Serial.println(stored.scale, 3);

    // Demonstrate update avoiding unnecessary writes
    const char message[] = "Hello 24AA025UID!";
    EEPROM24.update(32, reinterpret_cast<const uint8_t *>(message), sizeof(message));

    // Read back the message
    char buffer[sizeof(message)] = {0};
    EEPROM24.read(32, reinterpret_cast<uint8_t *>(buffer), sizeof(buffer));
    Serial.print("Message: ");
    Serial.println(buffer);

    printUid();
}

void loop() {
}
