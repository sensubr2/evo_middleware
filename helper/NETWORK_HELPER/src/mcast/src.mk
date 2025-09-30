COMPONENT_C_FILES:=     \
    IPHelperMcast.c
    
WIN_SRC=    \
    

LNX_SRC=    \
    

BSD_SRC=    \

ifeq ($(filter-out NDS_INTEL_X86_WIN_STBS_01 p_int_x86_win_lnux_stbs p_int_x86_win_stbs, $(NDS_PLATFORM)),)
    COMPONENT_C_FILES+= $(WIN_SRC)
else
    ifeq "$(findstring STM_ST20_OS20,$(NDS_PLATFORM))" "STM_ST20_OS20"
        COMPONENT_C_FILES+= $(BSD_SRC)
    else
        COMPONENT_C_FILES+= $(LNX_SRC)
    endif
endif
