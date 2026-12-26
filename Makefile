# tools
CC ?= gcc
WAYLAND_SCANNER ?= wayland-scanner

# dirs
SRC_DIR := src
BUILD_DIR := build
GEN_DIR := build/gen
OBJ_DIR := build/obj
BENCH_DIR := benchmark
ASSETS_DIR := assets

# flags
CFLAGS ?= -Wall -Wextra -I$(GEN_DIR) -DASSETS_DIR=\"$(HOME)/.local/share/lobcorp-battery-alert\"
LDFLAGS ?= -lasound -lpng -lsystemd -lwayland-client

# protocol files
WLR_SHELL_XML ?= /usr/share/wlr-protocols/unstable/wlr-layer-shell-unstable-v1.xml
WLR_SHELL_HDR := $(GEN_DIR)/wlr-layer-shell-unstable-v1-client.h
WLR_SHELL_SRC := $(GEN_DIR)/wlr-layer-shell-unstable-v1-protocol.c

XDG_SHELL_XML ?= /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml
XDG_SHELL_HDR := $(GEN_DIR)/xdg-shell-client.h
XDG_SHELL_SRC := $(GEN_DIR)/xdg-shell-protocol.c

# build artifacts
SRCS := $(shell find $(SRC_DIR) -name "*.c")
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o) \
        $(OBJ_DIR)/wlr-layer-shell-unstable-v1-protocol.o \
        $(OBJ_DIR)/xdg-shell-protocol.o

BENCH_SRCS := $(shell find $(BENCH_DIR) -name "*.c")
BENCH_BINS := $(BENCH_SRCS:$(BENCH_DIR)/%.c=$(BUILD_DIR)/%)

TARGET := $(BUILD_DIR)/lobcorp-bat

.PHONY: all clean bench install uninstall reinstall

all: $(TARGET)

# protocol gen
$(XDG_SHELL_HDR): $(XDG_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(XDG_SHELL_SRC): $(XDG_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

$(WLR_SHELL_HDR): $(WLR_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(WLR_SHELL_SRC): $(WLR_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

# benchmarks
$(BUILD_DIR)/bench_audio: $(BENCH_DIR)/bench_audio.c $(SRC_DIR)/audio/trumpet_play.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -O2 -g $^ -o $@ $(LDFLAGS)

bench: $(BENCH_BINS)
	for bin in $(BENCH_BINS); do \
		echo "--- $$bin ---"; \
		"$$bin"; \
	done

# compiling
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(WLR_SHELL_HDR) $(XDG_SHELL_HDR)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/wlr-layer-shell-unstable-v1-protocol.o: $(WLR_SHELL_SRC) $(WLR_SHELL_HDR)
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/xdg-shell-protocol.o: $(XDG_SHELL_SRC) $(XDG_SHELL_HDR)
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# linking
$(TARGET): $(OBJS)
	mkdir -p $(BUILD_DIR)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

# install
install: $(TARGET) 
	mkdir -p ~/.config/systemd/user/
	mkdir -p ~/.local/share/lobcorp-battery-alert/
	mkdir -p ~/.local/bin/
	cp ./assets/* ~/.local/share/lobcorp-battery-alert/
	cp ./build/lobcorp-bat ~/.local/bin/
	printf '%s\n' \
		'[Unit]' \
		'Description=Lobotomy corporation trumpet battery alert overlay' \
		'After=graphical-session.target' \
		'' \
		'[Service]' \
		'Type=simple' \
		'ExecStartPre=/bin/sh -c '\''for i in {1..30}; do [ -n "$$WAYLAND_DISPLAY" ] && exit 0; sleep 1; done; exit 1'\''' \
		'ExecStart=%h/.local/bin/lobcorp-bat' \
		'Restart=on-failure' \
		'RestartSec=5' \
		'' \
		'[Install]' \
		'WantedBy=default.target' \
		> ~/.config/systemd/user/lobcorp-battery-alert.service
	systemctl --user daemon-reload
	systemctl --user enable --now lobcorp-battery-alert.service

uninstall:
	systemctl --user disable --now lobcorp-battery-alert.service || true
	rm -f ~/.config/systemd/user/lobcorp-battery-alert.service
	rm -f ~/.local/bin/lobcorp-bat
	rm -rf ~/.local/share/lobcorp-battery-alert/

reinstall:
	$(MAKE) uninstall
	$(MAKE) install

# clean
clean:
	rm -rf $(BUILD_DIR)
