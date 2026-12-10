/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace config {

    constexpr size_t CFG_MAX_WIFI_NETWORKS = 10;
    constexpr size_t CFG_MAX_SSID_LEN = 33;
    constexpr size_t CFG_MAX_PASS_LEN = 65;
    constexpr size_t CFG_MAX_NTP_SERVERS = 3;
    constexpr size_t CFG_MAX_TZ_LEN = 64;

    struct WifiNetwork {
        char ssid[CFG_MAX_SSID_LEN];
        char pass[CFG_MAX_PASS_LEN];
    };

    struct TimeConfig {
        char timezone[CFG_MAX_TZ_LEN];
        char ntpServer[CFG_MAX_NTP_SERVERS][CFG_MAX_TZ_LEN];
    };

    /*
     * Storage seam. A platform provides one implementation; the core never
     * includes a platform header. Typed methods default to string storage so
     * a minimal implementation only needs the four string operations.
     */
    class Storage {
    public:
        virtual ~Storage() = default;

        /* Copy a stored string into out; return false when the key is absent. */
        virtual bool getString(const char *key, char *out, size_t outSize) = 0;

        /* Persist a string; return false on failure. */
        virtual bool putString(const char *key, const char *value) = 0;

        /* Read a bool; return defaultValue when the key is absent. */
        virtual bool getBool(const char *key, bool defaultValue) {
            char buffer[8];
            if (!getString(key, buffer, sizeof(buffer))) {
                return defaultValue;
            }
            return std::strcmp(buffer, "true") == 0;
        }

        /* Persist a bool. */
        virtual bool putBool(const char *key, bool value) {
            return putString(key, value ? "true" : "false");
        }

        /* Read an int32; return defaultValue when the key is absent. */
        virtual int32_t getInt(const char *key, int32_t defaultValue) {
            char buffer[24];
            if (!getString(key, buffer, sizeof(buffer))) {
                return defaultValue;
            }
            char *end = nullptr;
            long value = std::strtol(buffer, &end, 10);
            return end != buffer ? static_cast<int32_t>(value) : defaultValue;
        }

        /* Persist an int32. */
        virtual bool putInt(const char *key, int32_t value) {
            char buffer[24];
            std::snprintf(buffer, sizeof(buffer), "%ld", static_cast<long>(value));
            return putString(key, buffer);
        }

        /* Remove one key; return false on failure. */
        virtual bool remove(const char *key) = 0;

        /* Remove every key owned by the store. */
        virtual bool clear() = 0;
    };

    /* Optional hook for app-specific keys. */
    class Extension {
    public:
        virtual ~Extension() = default;

        /* Return the NVS namespace suffix for this extension. */
        virtual const char *name() const = 0;

        /* Load app-specific values from storage. */
        virtual bool load(Storage &storage) = 0;

        /* Persist app-specific values to storage. */
        virtual bool save(Storage &storage) const = 0;

        /* Reset app-specific values to their defaults. */
        virtual void clear() = 0;
    };

    /*
     * Single window on runtime configuration. Values live in fixed-size
     * buffers, so the store never allocates. begin() loads persisted values
     * and falls back to compile-time defaults for missing keys.
     */
    class ConfigStore {
    public:
        explicit ConfigStore(Storage &storage);

        /* Load persisted values and attach an optional extension. */
        bool begin(Extension *extension = nullptr);

        /* Return the stored hostname, or the default hostname when none is stored. */
        const char *hostname() const;

        /* Persist a hostname; an empty name removes it. Return false when the name is too long. */
        bool setHostname(const char *name);

        /* Set the hostname that applies when none is stored; it is not persisted. */
        void setDefaultHostname(const char *name);

        /* Return true when a password hash is stored. */
        bool passwordConfigured() const;

        /* Return the stored password hash, or an empty string. */
        const char *passwordHash() const;

        /* Persist an opaque password hash computed by the application. */
        bool setPasswordHash(const char *hash);

        /* Return the persisted session token, or an empty string. */
        const char *sessionToken() const;

        /* Persist a session token. */
        bool setSessionToken(const char *token);

        /* Return the number of configured WiFi networks. */
        size_t wifiNetworkCount() const;

        /* Return the network at index; index must be in range. */
        const WifiNetwork &wifiNetwork(size_t index) const;

        /* Replace all WiFi networks; return false when count is too large. */
        bool setWifiNetworks(const WifiNetwork *networks, size_t count);

        /* Return the time configuration. */
        const TimeConfig &timeConfig() const;

        /* Persist the time configuration. */
        bool setTimeConfig(const TimeConfig &time);

        /* Erase all stored values, including extension values. */
        bool factoryReset();

    private:
        Storage &_storage;
        Extension *_extension;
        char _hostname[33];
        char _defaultHostname[33];
        char _passwordHash[129];
        char _sessionToken[33];
        WifiNetwork _wifi[CFG_MAX_WIFI_NETWORKS];
        size_t _wifiCount;
        TimeConfig _time;
    };
}
