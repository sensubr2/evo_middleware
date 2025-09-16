
include $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/defines.mk

# The following definitions were moved here from 'xtvfs_libraries.mk'
#=====================================================================================
COMPONENT_CC_DEFINES_DEBUG += DEBUG 
COMPONENT_CC_DEFINES_DEBUG1 +=
COMPONENT_CC_DEFINES_NONDEBUG += MASS_PRODUCTION

ifeq ($(BUILD_SYSTEM), FUSION)
MODERN_PLATFORM = YES
else
COMPONENT_CC_DEFINES += USE_64DIV 
endif


ifneq ($(XTVFS_HIDE), )
	COMPONENT_CC_DEFINES += HIDE_DISK=$(XTVFS_HIDE)
else
	COMPONENT_CC_DEFINES +=
endif
ifneq ($(XTVFS_RELEASE), )
	COMPONENT_CC_DEFINES += RELEASE_DISK=$(XTVFS_RELEASE)
else
	COMPONENT_CC_DEFINES +=
endif

# Handle disk recovery options for BSky. Possible options:
# 1. SR3 - this is the default.
# 2. NO - no recvery at all.
# 3. PARTIAL_SR3 - partial SR3 recovery (no FATs recovery)
# Usage example: make -f xtvfs.make pvr2 BSKY_RECOVERY=PARTIAL_SR3

ifneq ($(BSKY_RECOVERY), )
	COMPONENT_CC_DEFINES += BSKY_$(BSKY_RECOVERY)_RECOVERY
else
	COMPONENT_CC_DEFINES += BSKY_FULL_RECOVERY
endif

# Handle XTVFS Init timeout flag
# XFS_INIT_TO is the number of seconds allowed for XTVFS init. If no value is given, default values are used.
ifdef XFS_INIT_TO
	COMPONENT_CC_DEFINES += XTVFS_INIT_TIMEOUT_MAKE=$(XFS_INIT_TO)
endif
#=====================================================================================


# The following definitions were moved here from 'makefile'
#=====================================================================================

ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    COMPONENT_CC_DEFINES += DEBUG
endif

# Setting Warnings as Errors for the Hermes compiler (MBOT platform).
ifeq ($(NDS_PLATFORM),mbot)
    COMPONENT_CC_OPTIONS_ADD = --quit_after_warnings
endif
#=====================================================================================

# not legacy platform
# low level HD driver supports close/reopen
ifeq ($(PLATFORM),lnx)
    MODERN_PLATFORM = YES
endif
ifeq ($(NDS_PLATFORM), nwnp)
    MODERN_PLATFORM = YES
endif

ifeq ($(MODERN_PLATFORM), YES)
    COMPONENT_CC_DEFINES += MODERN_PLATFORM
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif


