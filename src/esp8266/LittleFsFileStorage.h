/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#pragma once

#include <Arduino.h>
#include <LittleFS.h>

#include <cstdio>
#include <cstring>

#include "../ConfigStore.h"

namespace config {
    namespace esp8266 {

        /*
         * ESP8266 LittleFS implementation that stores each key in one file.
         * Include this header only on ESP8266 targets; the core never includes it.
         */
        class LittleFsFileStorage : public Storage {
        public:
            explicit LittleFsFileStorage(const char *prefix = "/cfg_")
                : _prefix(prefix) {
            }

            /* Mount LittleFS, formatting it when no filesystem is present. */
            bool begin(bool formatOnFail = true) {
                if (LittleFS.begin()) {
                    return true;
                }
                if (formatOnFail) {
                    LittleFS.format();
                    return LittleFS.begin();
                }
                return false;
            }

            bool getString(const char *key, char *out, size_t outSize) override {
                if (key == nullptr || out == nullptr || outSize == 0) {
                    return false;
                }
                char path[128];
                if (!makePath(key, path, sizeof(path))) {
                    return false;
                }
                File file = LittleFS.open(path, "r");
                if (!file) {
                    return false;
                }
                const size_t count = file.readBytes(out, outSize - 1);
                file.close();
                out[count] = '\0';
                return true;
            }

            bool putString(const char *key, const char *value) override {
                if (key == nullptr || value == nullptr) {
                    return false;
                }
                char path[128];
                char tmpPath[128];
                if (!makePath(key, path, sizeof(path))) {
                    return false;
                }
                std::snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);

                File file = LittleFS.open(tmpPath, "w");
                if (!file) {
                    return false;
                }
                const size_t written = file.print(value);
                file.flush();
                file.close();
                if (written != std::strlen(value)) {
                    LittleFS.remove(tmpPath);
                    return false;
                }

                LittleFS.remove(path);
                if (!LittleFS.rename(tmpPath, path)) {
                    LittleFS.remove(tmpPath);
                    return false;
                }
                return true;
            }

            bool remove(const char *key) override {
                if (key == nullptr) {
                    return false;
                }
                char path[128];
                if (!makePath(key, path, sizeof(path))) {
                    return false;
                }
                return LittleFS.remove(path);
            }

            /* Remove every file whose name starts with the configured prefix. */
            bool clear() override {
                bool ok = true;
                Dir dir = LittleFS.openDir("/");
                while (dir.next()) {
                    String name = dir.fileName();
                    if (!name.startsWith("/")) {
                        name = String("/") + name;
                    }
                    if (!name.startsWith(_prefix)) {
                        continue;
                    }
                    if (!LittleFS.remove(name)) {
                        ok = false;
                    }
                }
                return ok;
            }

        private:
            bool makePath(const char *key, char *out, size_t outSize) const {
                if (_prefix == nullptr || key == nullptr || outSize == 0) {
                    return false;
                }
                std::snprintf(out, outSize, "%s%s", _prefix, key);
                return out[0] != '\0';
            }

            const char *_prefix;
        };
    }
}
