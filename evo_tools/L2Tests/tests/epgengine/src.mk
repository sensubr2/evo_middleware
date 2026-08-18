##############################################################################
# Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published, adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Type of file :  CMake source-file list
#  Description  :  Defines SOURCE_FILES compiled for the epgengine L2 tests.
#  The current framework compiles the mandatory epgengine JNI bridge sources
#  that are covered by the available L2 stubs and mocks.
#
##############################################################################

set( SOURCE_FILES
    # Version-string accessors — no feature guards, only depends on version.h
    ${SRC_FILE_OFFSET}/epgengine/Native/code/epgengver.c

    # HDMI CEC JNI bridge — active when FEATURE_HDMI_CEC_SUPPORT is defined
    ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/hdmicec/nathdmicec.c

    # Videoguard JNI bridge — mandatory source for the epgengine L2 framework
    ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/videoguard/natvideoguard.c

    # Diagnostics JNI bridge — XTV diagnostics and CA/driver/hardware diagnostics
    ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c

    # Most Viewed User Data JNI bridge — channel statistics (natGetChannelList)
    # and EPG NVRAM genre info (natGetMostViewedInfo)
    ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/core/mostvieweduserdata.c

    # Java/JNI array & string utilities — JavaIntArrayFromCShortArray and
    # the other Java*/JNI helper functions are in-scope epgengine component
    # code (not external dependencies), so they are compiled as real code
    # here rather than mocked (see PR #1784 review).
    ${SRC_FILE_OFFSET}/epgengine/Native/code/natutil.c

)

###################
# End of Makefile #
###################
