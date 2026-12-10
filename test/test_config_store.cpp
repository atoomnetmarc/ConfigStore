/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#include "ConfigStore.h"
#include "ConfigStoreCli.h"

#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace {
    class MemoryStorage : public config::Storage {
    public:
        bool getString(const char *key, char *out, size_t outSize) override {
            auto it = _values.find(key);
            if (it == _values.end()) {
                return false;
            }
            size_t len = it->second.size();
            if (len >= outSize) {
                len = outSize - 1;
            }
            std::memcpy(out, it->second.c_str(), len);
            out[len] = '\0';
            return true;
        }

        bool putString(const char *key, const char *value) override {
            _values[key] = value;
            return true;
        }

        bool remove(const char *key) override {
            _values.erase(key);
            return true;
        }

        bool clear() override {
            _values.clear();
            return true;
        }

    private:
        std::map<std::string, std::string> _values;
    };

    class TestExtension : public config::Extension {
    public:
        const char *name() const override {
            return "test";
        }

        bool load(config::Storage &storage) override {
            char buffer[32];
            if (storage.getString("custom", buffer, sizeof(buffer))) {
                value = buffer;
            }
            return true;
        }

        bool save(config::Storage &storage) const override {
            return storage.putString("custom", value.c_str());
        }

        void clear() override {
            value.clear();
        }

        std::string value;
    };

    struct CommandDef {
        const char *name;
        std::function<void(int, char **)> handler;
        const char *help;
    };

    class FakeCli {
    public:
        bool registerCommand(const CommandDef &cmd) {
            commands.push_back(cmd);
            return true;
        }

        void writef(const char *format, ...) {
            char line[128];
            va_list args;
            va_start(args, format);
            vsnprintf(line, sizeof(line), format, args);
            va_end(args);
            output += line;
        }

        void write(const char *text) {
            output += text;
        }

        std::vector<CommandDef> commands;
        std::string output;
    };

    /* Verify that missing keys produce compile-time defaults. */
    void testDefaults() {
        MemoryStorage storage;
        config::ConfigStore store(storage);
        assert(store.begin());
        assert(std::string(store.hostname()).empty());
        assert(!store.passwordConfigured());
        assert(store.wifiNetworkCount() == 0);
    }

    /* Verify that values survive a reload from storage. */
    void testPersistence() {
        MemoryStorage storage;
        config::ConfigStore store(storage);
        assert(store.begin());
        assert(store.setHostname("device-1"));
        assert(store.setPasswordHash("hash-value"));
        assert(store.setSessionToken("token-value"));

        config::WifiNetwork networks[2] = {};
        std::strcpy(networks[0].ssid, "home");
        std::strcpy(networks[0].pass, "secret");
        std::strcpy(networks[1].ssid, "guest");
        assert(store.setWifiNetworks(networks, 2));

        config::ConfigStore reloaded(storage);
        assert(reloaded.begin());
        assert(std::string(reloaded.hostname()) == "device-1");
        assert(std::string(reloaded.passwordHash()) == "hash-value");
        assert(std::string(reloaded.sessionToken()) == "token-value");
        assert(reloaded.wifiNetworkCount() == 2);
        assert(std::string(reloaded.wifiNetwork(1).ssid) == "guest");
    }

    /* Verify that a second begin() does not duplicate WiFi networks. */
    void testBeginReload() {
        MemoryStorage storage;
        config::ConfigStore store(storage);
        config::WifiNetwork network = {};
        std::strcpy(network.ssid, "home");
        assert(store.setWifiNetworks(&network, 1));
        assert(store.begin());
        assert(store.begin());
        assert(store.wifiNetworkCount() == 1);
    }

    /* Verify that a hostname longer than the buffer is rejected. */
    void testHostnameTooLong() {
        MemoryStorage storage;
        config::ConfigStore store(storage);
        assert(store.begin());
        assert(store.setHostname("device-1"));
        assert(!store.setHostname("0123456789012345678901234567890123"));
        assert(std::string(store.hostname()) == "device-1");
    }

    /* Verify that an empty hostname removes the stored name and falls back to the default. */
    void testDefaultHostname() {
        MemoryStorage storage;
        config::ConfigStore store(storage);
        assert(store.begin());
        assert(store.setHostname(""));
        store.setDefaultHostname("device-default");
        assert(std::string(store.hostname()) == "device-default");
        assert(store.setHostname("device-1"));
        assert(std::string(store.hostname()) == "device-1");
        assert(store.setHostname(""));
        assert(std::string(store.hostname()) == "device-default");
        char buffer[33];
        assert(!storage.getString("hostname", buffer, sizeof(buffer)));
    }

    /* Verify that an extension loads and clears with the core. */
    void testExtension() {
        MemoryStorage storage;
        storage.putString("custom", "app-value");

        config::ConfigStore store(storage);
        TestExtension extension;
        assert(store.begin(&extension));
        assert(extension.value == "app-value");
        assert(extension.save(storage));

        assert(store.factoryReset());
        assert(extension.value.empty());
        assert(!store.passwordConfigured());
    }

    /* Verify that typed storage methods round-trip through string storage. */
    void testTypedStorage() {
        MemoryStorage storage;
        assert(storage.putBool("flag", true));
        assert(storage.getBool("flag", false));
        assert(storage.getBool("missing", true));
        assert(storage.putInt("position", 3945));
        assert(storage.getInt("position", -1) == 3945);
        assert(storage.getInt("missing", -1) == -1);
    }

    /* Verify that the CLI adapter registers the core commands. */
    void testCliAdapter() {
        MemoryStorage storage;
        config::ConfigStore store(storage);
        assert(store.begin());

        FakeCli cli;
        config::registerConfigCommands(cli, store);
        assert(cli.commands.size() == 4);
        assert(std::string(cli.commands[0].name) == "hostname");

        char name[] = "hostname device-2";
        char *argv[] = {name, name + 9};
        cli.commands[0].handler(2, argv);
        assert(std::string(store.hostname()) == "device-2");
    }
}

int main() {
    testDefaults();
    testPersistence();
    testBeginReload();
    testHostnameTooLong();
    testDefaultHostname();
    testExtension();
    testTypedStorage();
    testCliAdapter();
    return 0;
}
