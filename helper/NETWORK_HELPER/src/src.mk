COMPONENT_C_FILES:=     \
    IPHelperInit.c

#    IPHelperInitWnd.c
WIN_SRC=    \
    IPHelperRouteWnd.c  \
    IPHelperDNSWnd.c    \
    IPHelperIfWnd.c     \
    IPHelperLLWnd.c     \
    IPHelperMediaWnd.c  \
    IPHelperEventWnd.c

#    IPHelperInitLnx.c
LNX_SRC=    \
    IPHelperMsgSocketLnx.c \
    IPHelperRouteLnx.c     \
    IPHelperDNSLnx.c       \
    IPHelperIfLnx.c        \
    IPHelperLLLnx.c        \
    IPHelperMediaLnx.c     \
    IPHelperEventLnx.c 

#    IPHelperInitBsd.c
BSD_SRC=    \
    IPHelperMsgSocketBsd.c \
    IPHelperRouteBsd.c     \
    IPHelperDNSBsd.c       \
    IPHelperIfBsd.c        \
    IPHelperLLBsd.c        \
    IPHelperMediaBsd.c

ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_"
    COMPONENT_C_FILES+= $(WIN_SRC)
else
    ifeq "$(findstring STM_ST20_OS20,$(NDS_PLATFORM))" "STM_ST20_OS20"
        COMPONENT_C_FILES+= $(BSD_SRC)
    else
        COMPONENT_C_FILES+= $(LNX_SRC)
    endif
endif
