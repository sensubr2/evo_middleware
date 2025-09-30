########################
# ASMLIB SUB MODULES      #                              
########################
LIBRARIES_DIR_asmlib_mgr := $(ASM_ROOT)/src/asmlib_mgr/src
LIBRARIES_DIR_signaling := $(ASM_ROOT)/src/signaling/src
LIBRARIES_DIR_asm_wrapper := $(ASM_ROOT)/src/wrapper/src
LIBRARIES_DIR_mpl := $(ASM_ROOT)/src/mpl/src

ifneq ($(NDS_BUILD_TYPE_asm),)
ifneq ($(NDS_BUILD_TYPE_asm), release)
	COMPONENT_CC_INHERITABLE_DEFINES += ASM_CONFIG_DEBUG_ON
endif
endif

ifeq ($(ASM_TEST_ENV),YES) 
 COMPONENT_CC_INHERITABLE_DEFINES += ASM_TEST_ENV_
endif
