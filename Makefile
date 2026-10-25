CMAKE := cmake
JOBS := $(shell nproc 2>/dev/null || echo 1)

BUILD_DIR := build
PREFIX ?= /usr

.PHONY: all configure run install uninstall clean distclean

all: configure
	$(CMAKE) --build $(BUILD_DIR) -j$(JOBS)

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)
		-DCMAKE_BUILD_TYPE=Release
		-DCMAKE_INSTALL_PREFIX=$(PREFIX)

run: all
	./$(BUILD_DIR)/feather

install: all
	$(CMAKE) --install $(BUILD_DIR) --prefix $(PREFIX)

uninstall:
	rm -f $(PREFIX)/bin/feather
	rm -f $(PREFIX)/share/wayland-sessions/feather.desktop

clean:
	rm -rf $(BUILD_DIR)

distclean: clean