ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_C_FILES:= httpserver_version.c
else
COMPONENT_C_FILES:= httpserver_evolution_version.c
endif
COMPONENT_GCOV_C_FILES:=$(COMPONENT_C_FILES)

COMPONENT_LINT_C_FILES:=$(COMPONENT_C_FILES)
