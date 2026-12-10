/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "../ConfigStore.h"

namespace config {
    namespace esp32 {

        /*
         * ESP32 NVS implementation of the Storage seam. Include this header
         * only on ESP32 targets; the core ConfigStore never includes it.
         */
        class PreferencesStorage : public Storage {
        public:
            explicit PreferencesStorage(const char *namespaceName)
                : _namespace(namespaceName) {
            }

            /* Open the NVS namespace. */
            bool begin(bool readOnly = false) {
                return _prefs.begin(_namespace, readOnly);
            }

            /* Close the NVS namespace. */
            void end() {
                _prefs.end();
            }

            bool getString(const char *key, char *out, size_t outSize) override {
                if (!_prefs.isKey(key)) {
                    return false;
                }
                String value = _prefs.getString(key, "");
                size_t len = value.length();
                if (len >= outSize) {
                    len = outSize - 1;
                }
                std::memcpy(out, value.c_str(), len);
                out[len] = '\0';
                return true;
            }

            bool putString(const char *key, const char *value) override {
                return _prefs.putString(key, value) == std::strlen(value) && _prefs.isKey(key);
            }

            bool getBool(const char *key, bool defaultValue) override {
                return _prefs.getBool(key, defaultValue);
            }

            bool putBool(const char *key, bool value) override {
                return _prefs.putBool(key, value) > 0;
            }

            int32_t getInt(const char *key, int32_t defaultValue) override {
                return _prefs.getInt(key, defaultValue);
            }

            bool putInt(const char *key, int32_t value) override {
                return _prefs.putInt(key, value) > 0;
            }

            bool remove(const char *key) override {
                return _prefs.remove(key) > 0;
            }

            bool clear() override {
                return _prefs.clear();
            }

        private:
            Preferences _prefs;
            const char *_namespace;
        };
    }
}
