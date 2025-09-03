
# Add our module name to the list so it can be processed later
HDI_MODULES += BN

# Define the path so we don't have to repeat it
BN_PATH = $(HDI_ROOT)/bn

# The path(s) to our includes
BN_INCLUDES = $(BN_PATH)

# The list of our source files
BN_SOURCES  = $(BN_PATH)/bn_add.cpp
BN_SOURCES += $(BN_PATH)/bn_asm.cpp
BN_SOURCES += $(BN_PATH)/bn_ctx.cpp
BN_SOURCES += $(BN_PATH)/bn_div.cpp
BN_SOURCES += $(BN_PATH)/bn_exp2.cpp
BN_SOURCES += $(BN_PATH)/bn_exp.cpp
BN_SOURCES += $(BN_PATH)/bn_gcd.cpp
BN_SOURCES += $(BN_PATH)/bn_lib.cpp
BN_SOURCES += $(BN_PATH)/bn_mod.cpp
BN_SOURCES += $(BN_PATH)/bn_mont.cpp
BN_SOURCES += $(BN_PATH)/bn_mul.cpp
BN_SOURCES += $(BN_PATH)/bn_print.cpp
BN_SOURCES += $(BN_PATH)/bn_shift.cpp
BN_SOURCES += $(BN_PATH)/bn_sqr.cpp
BN_SOURCES += $(BN_PATH)/bn_word.cpp
BN_SOURCES += $(BN_PATH)/dsa.cpp
BN_SOURCES += $(BN_PATH)/mem_clr.c
BN_SOURCES += $(BN_PATH)/sha1_one.c
BN_SOURCES += $(BN_PATH)/sha1dgst.c

# The list of our defines
BN_DEFINES  = 


