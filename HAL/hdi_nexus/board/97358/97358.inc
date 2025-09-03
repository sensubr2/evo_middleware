
# Add our module name to the list so it can be processed later
HDI_MODULES += 97358

# Define the path so we don't have to repeat it. Make sure we use BOARD_PATH
# as defined by board.inc -- this may be pointed at an OEM-specific location
97358_PATH = $(BOARD_PATH)/97358

# The path(s) to our includes
97358_INCLUDES  = $(97358_PATH)/inc
97358_INCLUDES += $(97358_PATH)/bsp

# The list of our source files
97358_SOURCES += $(97358_PATH)/bsp/bspcfg.c
97358_SOURCES += $(97358_PATH)/bsp/reset.s
97358_SOURCES += $(97358_PATH)/bsp/rts.c
97358_SOURCES += $(97358_PATH)/bsp/pwrdn.c
97358_SOURCES += $(97358_PATH)/bsp/gpio.c
97358_SOURCES += $(97358_PATH)/bsp/pinmux.c


# The list of our defines
97358_DEFINES  = 

