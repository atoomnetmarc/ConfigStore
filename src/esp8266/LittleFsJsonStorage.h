/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

#include <cstdio>

#include "../ConfigStore.h"

namespace config {
    namespace esp8266 {

        /*
         * ESP8266 LittleFS implementation that keeps one JSON document.
         * Include this header only on ESP8266 targets; the core never includes it.
         */
        class LittleFsJsonStorage : public Storage {
        public:
            explicit LittleFsJsonStorage(const char *path = "/config.json",
                                         const char *tmpPath = "/config.json.tmp")
                : _path(path), _tmpPath(tmpPath) {
            }

            /* Mount LittleFS and load the JSON document when it exists. */
            bool begin(bool formatOnFail = true) {
                if (!LittleFS.begin()) {
                    if (!formatOnFail) {
                        return false;
                    }
                    LittleFS.format();
                    if (!LittleFS.begin()) {
                        return false;
                    }
                }

                _doc.clear();
                File file = LittleFS.open(_path, "r");
                if (file) {
                    const DeserializationError error = deserializeJson(_doc, file);
                    file.close();
                    if (error != DeserializationError::Ok) {
                        _doc.clear();
                    }
                }
                return true;
            }

            bool getString(const char *key, char *out, size_t outSize) override {
                if (key == nullptr || out == nullptr || outSize == 0) {
                    return false;
                }
                const JsonVariant value = _doc[key];
                if (value.isNull()) {
                    return false;
                }
                const char *text = value.as<const char *>();
                if (text == nullptr) {
                    return false;
                }
                size_t length = std::strlen(text);
                if (length >= outSize) {
                    length = outSize - 1;
                }
                std::memcpy(out, text, length);
                out[length] = '\0';
                return true;
            }

            bool putString(const char *key, const char *value) override {
                if (key == nullptr || value == nullptr) {
                    return false;
                }
                _doc[key] = value;
                return save();
            }

            bool getBool(const char *key, bool defaultValue) override {
                const JsonVariant value = _doc[key];
                return value.isNull() ? defaultValue : value.as<bool>();
            }

            bool putBool(const char *key, bool value) override {
                if (key == nullptr) {
                    return false;
                }
                _doc[key] = value;
                return save();
            }

            int32_t getInt(const char *key, int32_t defaultValue) override {
                const JsonVariant value = _doc[key];
                return value.isNull() ? defaultValue : value.as<int32_t>();
            }

            bool putInt(const char *key, int32_t value) override {
                if (key == nullptr) {
                    return false;
                }
                _doc[key] = value;
                return save();
            }

            bool remove(const char *key) override {
                if (key == nullptr) {
                    return false;
                }
                _doc.remove(key);
                return save();
            }

            bool clear() override {
                _doc.clear();
                if (!LittleFS.remove(_path)) {
                    return !LittleFS.exists(_path);
                }
                return true;
            }

        private:
            bool save() {
                File file = LittleFS.open(_tmpPath, "w");
                if (!file) {
                    return false;
                }
                const size_t written = serializeJson(_doc, file);
                file.flush();
                file.close();
                if (written == 0) {
                    LittleFS.remove(_tmpPath);
                    return false;
                }

                LittleFS.remove(_path);
                if (!LittleFS.rename(_tmpPath, _path)) {
                    LittleFS.remove(_tmpPath);
                    return false;
                }
                return true;
            }

            JsonDocument _doc;
            const char *_path;
            const char *_tmpPath;
        };
    }
}
