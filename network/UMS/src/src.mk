COMPONENT_C_FILES := interface/ums_if.c
COMPONENT_C_FILES += interface/ums_fmt.c
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES += ums_version.c
else
COMPONENT_C_FILES += ums_evolution_version.c
endif
