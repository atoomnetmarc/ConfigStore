CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror

build/test_config_store: test/test_config_store.cpp src/ConfigStore.cpp src/ConfigStore.h src/ConfigStoreCli.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) -I src test/test_config_store.cpp src/ConfigStore.cpp -o $@

.PHONY: test clean
test: build/test_config_store
	./build/test_config_store

clean:
	rm -rf build
