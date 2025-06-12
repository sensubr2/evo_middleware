BUILD_OPTS ?= ../../build.opts
-include $(BUILD_OPTS)
OBJ_DIR ?= .

SSPK_DIR=$(CURDIR)/../SSPK-release-V1_5/Source

export ENDIAN ?= LITTLE
export MSPK_ROOT = $(SSPK_DIR)
export MSPK_PLATFORM = Linux
export SSPK_HEADERS := $(SSPK_DIR)/inc
ifeq (, $(filter -DNDEBUG, $(CFLAG_BUILD_OPTS)))
export MSPK_BUILDOPTIONS=ALL_COMPONENTS_SPEW:ON
export MSPK_FLAVOR=chk
else
export MSPK_BUILDOPTIONS=ALL_COMPONENTS_SPEW:OFF,DEBUGINFO:OFF
export MSPK_FLAVOR=shp
endif
export LOCAL_PLATFORM_CPP_FLAGS?=$(CFLAG_BUILD_OPTS_LIB)

export ABR_DIR ?= $(CURDIR)/..

SSPK_WRAPPER_SRC_DIR=src
MSPK_PLATFORM_DIR=${CURDIR}/Platform/$(MSPK_PLATFORM)
SSPK_PLATFORM_DIR=$(SSPK_DIR)/Platform/$(MSPK_PLATFORM)
SSPK_COMPONENTS=$(SSPK_DIR)/Components
MS_BITS=$(MSPK_PLATFORM_DIR) $(SSPK_COMPONENTS)

.PHONY: all $(SSPK_WRAPPER_SRC_DIR) $(MS_BITS)

all : $(SSPK_WRAPPER_SRC_DIR) 

$(SSPK_WRAPPER_SRC_DIR): $(MS_BITS)
	$(MAKE) --directory $@ --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/src

$(MS_BITS): $(SSPK_PLATFORM_DIR)
	$(MAKE) --directory $@ --makefile=makefile.pk VTARGET=mspk_all mspk_all MSPK_ROOT=$(SSPK_DIR) MSPK_OUTPUT=$(OBJ_DIR) OUTPUT_ROOT=$(OBJ_DIR)/src \
	VGCDRM_DIR=$(VGCDRM_DIR) SYSTEMCOMMON_DIR=$(SYSTEMCOMMON_DIR) SSPK_WRAPPER_DIR=$(CURDIR) \
	ENV_COMPILE_FLAGS="$(CFLAG_BUILD_OPTS) -fno-builtin -fno-exceptions -DNeedFunctioPrototypes=1 -DIS_$(ENDIAN)_ENDIAN $(patsubst %,-D%,$(COMPONENT_CC_DEFINES))";

# Do nothing for a "mostlyclean" target
mostlyclean:

clean: mostlyclean $(SSPK_PLATFORM_DIR)
# Clean MS_BITS
	for d in $(MS_BITS); 	\
	do			\
	  echo Cleaning in $$d; \
	  $(MAKE) --directory=$$d --makefile=makefile.pk VTARGET=mspk_clean mspk_clean MSPK_ROOT=$(SSPK_DIR) MSPK_OUTPUT=$(OBJ_DIR) OUTPUT_ROOT=$(OBJ_DIR)/src; \
	done
# Clean SSPK_WRAPPER_SRC_DIR
	$(MAKE) --directory $(SSPK_WRAPPER_SRC_DIR) --makefile=build.mk clean OBJ_DIR=$(OBJ_DIR)/src
# Nuke 'em from orbit - it's the only way to be sure...
	find $(OBJ_DIR) -name "*.o" -exec rm -f {} \;		
	find $(OBJ_DIR) -name "*.a" -exec rm -f {} \;		

# Symbolic link from within the MS' SSPK tree into our platform implementation.
$(SSPK_PLATFORM_DIR):
	-ln -s $(MSPK_PLATFORM_DIR) $(SSPK_PLATFORM_DIR)
