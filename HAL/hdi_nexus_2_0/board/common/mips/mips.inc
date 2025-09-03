
# Add our module name to the list so it can be processed later
HDI_MODULES += MIPS

# Define the path so we don't have to repeat it
MIPS_PATH = $(HDI4_TOP)/board/common/mips

# The path(s) to our includes
MIPS_INCLUDES = $(MIPS_PATH)

# The list of our source files
#MIPS_SOURCES  = $(MIPS_PATH)/cache.s
MIPS_SOURCES += $(MIPS_PATH)/cacheALib.s
MIPS_SOURCES += $(MIPS_PATH)/cache_lib.s
MIPS_SOURCES += $(MIPS_PATH)/cpuctrl.s
#MIPS_SOURCES += $(MIPS_PATH)/rac.s
#MIPS_SOURCES += $(MIPS_PATH)/tlb.s

# The list of our defines
MIPS_DEFINES  = 




	

