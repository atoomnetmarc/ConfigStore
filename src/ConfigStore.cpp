/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#include "ConfigStore.h"

#include <cstdio>
#include <cstring>

namespace config {
    namespace {
        /* Copy at most outSize - 1 bytes and always terminate. */
        void copyString(char *out, size_t outSize, const char *value) {
            if (value == nullptr) {
                out[0] = '\0';
                return;
            }

            size_t len = std::strlen(value);
            if (len >= outSize) {
                len = outSize - 1;
            }

            std::memcpy(out, value, len);
            out[len] = '\0';
        }

        /* Build a numbered key such as wifi3_ssid. */
        void wifiKey(char *out, size_t outSize, size_t index, const char *suffix) {
            std::snprintf(out, outSize, "wifi%zu_%s", index, suffix);
        }
    }

    ConfigStore::ConfigStore(Storage &storage)
        : _storage(storage), _extension(nullptr), _hostname{}, _defaultHostname{}, _passwordHash{}, _sessionToken{}, _wifi{}, _wifiCount(0), _time{} {
    }

    bool ConfigStore::begin(Extension *extension) {
        _extension = extension;
        _wifiCount = 0;

        char buffer[256];
        if (_storage.getString("hostname", buffer, sizeof(buffer))) {
            setHostname(buffer);
        }
        if (_storage.getString("password_hash", buffer, sizeof(buffer))) {
            setPasswordHash(buffer);
        }
        if (_storage.getString("session_token", buffer, sizeof(buffer))) {
            setSessionToken(buffer);
        }
        if (_storage.getString("timezone", buffer, sizeof(buffer))) {
            copyString(_time.timezone, sizeof(_time.timezone), buffer);
        }

        char key[32];
        for (size_t i = 0; i < CFG_MAX_NTP_SERVERS; ++i) {
            std::snprintf(key, sizeof(key), "ntp%zu", i);
            if (_storage.getString(key, buffer, sizeof(buffer))) {
                copyString(_time.ntpServer[i], sizeof(_time.ntpServer[i]), buffer);
            }
        }

        for (size_t i = 0; i < CFG_MAX_WIFI_NETWORKS; ++i) {
            WifiNetwork network;
            wifiKey(key, sizeof(key), i, "ssid");
            if (!_storage.getString(key, buffer, sizeof(buffer))) {
                break;
            }
            copyString(network.ssid, sizeof(network.ssid), buffer);

            wifiKey(key, sizeof(key), i, "pass");
            if (!_storage.getString(key, buffer, sizeof(buffer))) {
                break;
            }
            copyString(network.pass, sizeof(network.pass), buffer);
            _wifi[i] = network;
            ++_wifiCount;
        }

        return _extension == nullptr || _extension->load(_storage);
    }

    const char *ConfigStore::hostname() const {
        return _hostname[0] != '\0' ? _hostname : _defaultHostname;
    }

    bool ConfigStore::setHostname(const char *name) {
        if (name == nullptr || std::strlen(name) >= sizeof(_hostname)) {
            return false;
        }

        bool stored = _hostname[0] != '\0';
        copyString(_hostname, sizeof(_hostname), name);
        if (name[0] == '\0') {
            return !stored || _storage.remove("hostname");
        }
        return _storage.putString("hostname", _hostname);
    }

    void ConfigStore::setDefaultHostname(const char *name) {
        copyString(_defaultHostname, sizeof(_defaultHostname), name);
    }

    bool ConfigStore::passwordConfigured() const {
        return _passwordHash[0] != '\0';
    }

    const char *ConfigStore::passwordHash() const {
        return _passwordHash;
    }

    bool ConfigStore::setPasswordHash(const char *hash) {
        if (hash == nullptr) {
            return false;
        }

        copyString(_passwordHash, sizeof(_passwordHash), hash);
        return _storage.putString("password_hash", _passwordHash);
    }

    const char *ConfigStore::sessionToken() const {
        return _sessionToken;
    }

    bool ConfigStore::setSessionToken(const char *token) {
        if (token == nullptr) {
            return false;
        }

        copyString(_sessionToken, sizeof(_sessionToken), token);
        return _storage.putString("session_token", _sessionToken);
    }

    size_t ConfigStore::wifiNetworkCount() const {
        return _wifiCount;
    }

    const WifiNetwork &ConfigStore::wifiNetwork(size_t index) const {
        return _wifi[index];
    }

    bool ConfigStore::setWifiNetworks(const WifiNetwork *networks, size_t count) {
        if (networks == nullptr && count > 0) {
            return false;
        }
        if (count > CFG_MAX_WIFI_NETWORKS) {
            return false;
        }

        for (size_t i = 0; i < count; ++i) {
            _wifi[i] = networks[i];
        }
        _wifiCount = count;

        char key[32];
        for (size_t i = 0; i < CFG_MAX_WIFI_NETWORKS; ++i) {
            wifiKey(key, sizeof(key), i, "ssid");
            if (i < _wifiCount) {
                _storage.putString(key, _wifi[i].ssid);
            } else {
                _storage.remove(key);
            }

            wifiKey(key, sizeof(key), i, "pass");
            if (i < _wifiCount) {
                _storage.putString(key, _wifi[i].pass);
            } else {
                _storage.remove(key);
            }
        }

        return true;
    }

    const TimeConfig &ConfigStore::timeConfig() const {
        return _time;
    }

    bool ConfigStore::setTimeConfig(const TimeConfig &time) {
        _time = time;
        _storage.putString("timezone", _time.timezone);

        char key[32];
        for (size_t i = 0; i < CFG_MAX_NTP_SERVERS; ++i) {
            std::snprintf(key, sizeof(key), "ntp%zu", i);
            _storage.putString(key, _time.ntpServer[i]);
        }

        return true;
    }

    bool ConfigStore::factoryReset() {
        _hostname[0] = '\0';
        _passwordHash[0] = '\0';
        _sessionToken[0] = '\0';
        _wifiCount = 0;
        _time = TimeConfig{};

        if (_extension != nullptr) {
            _extension->clear();
        }

        return _storage.clear();
    }
}
