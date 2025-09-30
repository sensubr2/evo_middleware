# Including this file must be right after the component name in makefile. file
ifneq ($(NDS_BUILD_SYSTEM), EVOLUTION)
	include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
	PAN_MK_PROJ=evolution
	PAN_MK_MW=evo
	COMPONENT_CC_DEFINES += LINT_ERRORS_ONLY=
	COMPONENT_CC_DEFINES += LINT_RESTORE=
	COMPONENT_CC_DEFINES += PAN_CC_MW_$(PAN_MK_MW)
	COMPONENT_CC_DEFINES += $(PAN_PROJ_CC)
	ifneq (release, $(NDS_BUILD_TYPE))
		COMPONENT_CC_DEFINES += PAN_CC_MEM_DBG
	endif	
	FUSION_PROFILE_DEFINES := FUSION_PANORAMA_SUPPORTED
	ifeq ($(NDS_BUILD_TYPE), debug)
		GLOBAL_DEFINES += DEBUG
		GLOBAL_DEFINES += DIAG_DEBUG
	endif
	ifeq ($(NDS_BUILD_TYPE), release)
		GLOBAL_DEFINES += RELEASE
		ifeq (YES,$(DIAG_RELEASE_MIL))
			GLOBAL_DEFINES += DIAG_RELEASE_MIL
		else
			GLOBAL_DEFINES += DIAG_RELEASE
		endif
	endif
	ifeq ($(NDS_BUILD_TYPE), release)
		ifeq ($(strip $(NDS_BUILD_TYPE_$(COMPONENT_NAME))), debug_selected)
			ifeq (YES,$(DIAG_ENABLE_ALL_LEVELS))
				GLOBAL_DEFINES += RELEASE_DBG
				GLOBAL_DEFINES += DIAG_DEBUG
			else
				GLOBAL_DEFINES += RELEASE_DBG
				GLOBAL_DEFINES += DIAG_RELEASE_DBG
			endif
		endif
	endif
endif
