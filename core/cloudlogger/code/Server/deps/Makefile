SUPPORTED_TARGETS :=

TARGET  := $(MAKECMDGOALS)

THIS_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
NDS_ROOT := $(abspath $(THIS_DIR)/../../../..)

include targets/targets.mk

ifeq ($(TARGET), x86_64)
PREFIX  := $(PWD)/build/$(TARGET)/out/NDS
DESTDIR :=
else
PREFIX  := /NDS
DESTDIR := $(PWD)/build/$(TARGET)/out
endif

export DESTDIR

# Check if TARGET is supported
ifeq ($(filter $(TARGET),$(SUPPORTED_TARGETS)),)
    $(info Invalid command `make $(TARGET)`)
    # MAKECMDGOALS=help
endif

.PHONY: default
default: help

help:
	@echo ""
	@echo "This Makefile builds cloudlogger dependencies"
	@echo "Run command:"
	@echo "\t\`make <target>\`"
	@echo ""
	@echo "Example: To build for aophysb3_IVP target run"
	@echo "\t \`make aophysb3\`"
	@echo ""
	@echo "list of supported platforms [$(SUPPORTED_TARGETS)]"

$(SUPPORTED_TARGETS): target_$(TARGET)

target_$(TARGET): build/$(TARGET)/CMakeCache.txt
	make -C build/$(TARGET) VERBOSE=1 -j4

build/$(TARGET)/CMakeCache.txt: CMakeLists.txt
	cmake -DCMAKE_VERBOSE_MAKEFILE=1 \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX=$(PREFIX) \
		-DCMAKE_FIND_ROOT_PATH=$(DESTDIR)$(PREFIX) \
		-DCMAKE_TOOLCHAIN_FILE=$($(TARGET)_TOOLCHAIN_FILE) \
		-DOPENSSL_VERSION=$($(TARGET)_OPENSSL_VERSION) \
		-DBUILD_SHARED_LIBS=$($(TARGET)_ENABLE_SHARED) -S . -B build/$(TARGET)
