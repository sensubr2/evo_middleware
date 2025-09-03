
# Add our module name to the list so it can be processed later
HDI_MODULES += BSP

# Define the path so we don't have to repeat it
BSP_PATH = $(HDI4_TOP)/board/common/bsp

# The path(s) to our includes
BSP_INCLUDES = $(BSP_PATH)

# The list of our source files
BSP_SOURCES  = $(BSP_PATH)/int1.c
BSP_SOURCES += $(BSP_PATH)/bsp/sbrk.c
BSP_SOURCES += $(BSP_PATH)/bsp/boot.c
BSP_SOURCES += $(BSP_PATH)/bsp/bcmtaskmgr.c


# The list of our defines
BSP_DEFINES  = 




	

