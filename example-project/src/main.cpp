/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#include <Arduino.h>
#include <Preferences.h>

#include <cstring>

#include "ConfigStore.h"
#include "ConfigStoreCli.h"
#include "SerialCli.h"

namespace {
    /* Adapt ESP32 Preferences to the ConfigStore storage seam. */
    class PreferencesStorage : public config::Storage {
    public:
        bool begin() {
            return _prefs.begin("example", false);
        }

        bool getString(const char *key, char *out, size_t outSize) override {
            String value = _prefs.getString(key, "");
            if (value.length() == 0) {
                return false;
            }

            size_t len = value.length();
            if (len >= outSize) {
                len = outSize - 1;
            }
            std::memcpy(out, value.c_str(), len);
            out[len] = '\0';
            return true;
        }

        bool putString(const char *key, const char *value) override {
            return _prefs.putString(key, value) > 0;
        }

        bool remove(const char *key) override {
            return _prefs.remove(key) > 0;
        }

        bool clear() override {
            return _prefs.clear();
        }

    private:
        Preferences _prefs;
    };

    PreferencesStorage storage;
    config::ConfigStore store(storage);
    cli::SerialCli serialCli([](const char *data, size_t len) {
        Serial.write(reinterpret_cast<const uint8_t *>(data), len);
    },
                             "ConfigStore Example");
}

void setup() {
    Serial.begin(115200);
    storage.begin();
    store.begin();

    config::registerConfigCommands(serialCli, store);
    serialCli.write("ConfigStore ready. Try 'help'.\r\n");
}

void loop() {
    while (Serial.available()) {
        serialCli.feed(static_cast<char>(Serial.read()));
    }
}
