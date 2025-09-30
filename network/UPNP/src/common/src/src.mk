# C files of the UPNP common component

ifeq ($(NDS_BUILD_SYSTEM), FUSION)	

COMPONENT_C_FILES :=\
		non_posix_subset_functions.c \
		osport.c \
		../../upnp_version.c \
		osport_timer.c

else

COMPONENT_C_FILES :=\
		non_posix_subset_functions.c \
		osport.c \
		osport_timer.c

endif
		
#include all the C files for the MISRA check (developped by NDS)
COMPONENT_LINT_C_FILES :=\
		osport.c \
		osport_timer.c

#include all the C files for the GCOV check (developped by NDS)
COMPONENT_GCOV_C_FILES := $(COMPONENT_C_FILES)