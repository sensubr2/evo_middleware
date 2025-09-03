
# Add our module name to the list so it can be processed later
HDI_MODULES += BOARD

# Define the path so we don't have to repeat it
# Use one directory for Broadcom reference builds, another for customer builds. 
ifneq ($(findstring $(HDI4_BOARD), 97401 97454 97453 97325 97358), )
BOARD_PATH = $(HDI4_TOP)/board
else
ifndef HDI4_OEM_TOP
$(warning $(HDI4_BOARD) is not a standard Broadcom board configuration. HDI4_OEM_TOP must be defined)
$(error HDI4_OEM_TOP is the root directory of the OEM specific board configurations)
endif
BOARD_PATH = $(HDI4_OEM_TOP)
endif

# Define the path for the board-level common modules
BOARD_CMN_PATH = $(HDI4_TOP)/board/common

# The path(s) to our includes
BOARD_INCLUDES = 

# The list of our source files
BOARD_SOURCES  = 

# The list of our defines
BOARD_DEFINES  = 

# include board-specific modules
include $(BOARD_PATH)/$(HDI4_BOARD)/$(HDI4_BOARD).inc

# Include board-common modules
include $(BOARD_CMN_PATH)/bsp/bsp.inc
include $(BOARD_CMN_PATH)/mips/mips.inc
include $(BOARD_CMN_PATH)/sde/sde.inc
include $(BOARD_CMN_PATH)/ucos/ucos.inc
