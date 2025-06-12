COMPONENT_C_FILES:=

WIN_SRC=    \
    IPHelperTunWnd.c    \


LNX_SRC=    \
    IPHelperTunLnx.c       \


BSD_SRC=    \
    IPHelperTunBsd.c       \

ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_"
    COMPONENT_C_FILES+= $(WIN_SRC)
else
    ifeq "$(findstring STM_ST20_OS20,$(NDS_PLATFORM))" "STM_ST20_OS20"
        COMPONENT_C_FILES+= $(BSD_SRC)
    else
        COMPONENT_C_FILES+= $(LNX_SRC)
    endif
endif
