##############################################################################
# Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
##############################################################################
#
#  File Name    :  defines.mk
#  Type of file :  CMake definitions
#  Description  :  Compile-time flags for the epgengine L2 test build.
#
#  Scope 2 — Feature-resolved subset matching current L2 defines/build profile
#  ---------------------------------------------------------------------------
#  Only the flags required to compile epgengver.c and nathdmicec.c are set:
#
#    FEATURE_HDMI_CEC_SUPPORT   - enables nathdmicec.c function bodies
#    NATEXPORT=extern           - JNI export qualifier (no JVM, plain extern)
#    NATCALL=                   - JNI calling convention (empty on Linux)
#    API=40                     - selects XTV API version 4.0
#
#  FEATURE_STANDARD_JNI is intentionally NOT set: it causes natdata_std.h to
#  redefine NATEXPORT→JNIEXPORT and NATCALL→JNICALL (JVM-specific macros
#  absent from the L2 jni.h stub), which would produce compile errors in any
#  file that includes natdata.h.  Neither epgengver.c nor nathdmicec.c
#  include natdata.h so the flag is not needed here.
#
#  EPGE_NV_* constants are required because hdmicec.h → storage_api.h uses
#  them for struct array-size computations.
#
##############################################################################

add_definitions(
    -DFEATURE_HDMI_CEC_SUPPORT
    -DFEATURE_FFS
    -DNATEXPORT=extern
    -DNATCALL=
    -DAPI=40
    -DMW_CORE
    -DDIAG_DEBUG_LEVEL=0
    -DL2_TEST_BUILD
    # SAL-style annotation macros used by natlocator.h (defined as empty)
    -D_in_=
    -D_in_out_=
    # EPGE_NV_* constants required by storage_api.h struct array sizes
    -DEPGE_NV_XTV_GENERAL_SETTINGS=1
    -DEPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS=2
    -DEPGE_NV_MAX_ENTRY_POINTS=16
    -DEPGE_NV_MAX_BLOCKED_SERVICES=50
    -DEPGE_NV_MAX_FAV_SERVICES=50
    -DEPGE_NV_MAX_NUM_USERS=4
    -DEPGE_NV_NUM_CURRENCY_FORMAT=1
    -DEPGE_NV_MAX_EPG_BUFFER_SIZE=20
    -DEPGE_NV_MAX_LNB_CONFIG=4
    -DEPGE_NV_MAX_NETWORK_CONFIG=4
    -DEPGE_NV_MAX_NETWORK_INFO=4
    -DEPGE_NV_MAX_OTHER_NETWORK_SERVICES=0
    -DEPGE_NV_SCART_SETTINGS=1
    -DEPGE_NV_HD_SETTINGS=1
    -DEPGE_NV_SATCR_CONFIG=1
    -DEPGE_NV_MAX_AUDIO_PORTS=2
    -DEPGE_NV_MAX_AUTOSTANDBY_CONFIG=1
    -DEPGE_NV_MAX_BISS_WORDS=1
    -DEPGE_NV_NUM_DU_CFG=0
    -DEPGE_NV_CALLER_ID_CONFIG=0
    -DEPGE_NV_IP_CONFIG=1
    -DEPGE_NV_MAX_REMOTE_BOOKING=50
    -DEPGE_NV_PPC_CONFIG=1
    -DEPGE_NV_NUM_CARD_PPV_SLOT=50
    -DEPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS=0
    -DEPGE_NV_USER_MONITORING_CONFIG=1
    -DEPGE_NV_NUM_HOME_TS_REF=0
    -DEPGE_NV_PIN_CONTROL_CONFIG=0
    -DEPGE_NV_MAX_SECONDARY_PIN_CONTROL=0
    -DEPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO=1
    -DEPGE_NV_MAX_STORAGE_DEVICE=0
    -DEPGE_NV_MAX_THEME=0
    -DEPGE_NV_NUM_SCREENSAVER_SETTINGS=0
    -DEPGE_NV_STORAGE_DEVICE_CONTROL_CONFIG=0
    -DEPGE_NV_ENABLE_FRONT_END_TYPE=0
    -DEPGE_NV_PSB_CONFIG=1
    -DEPGE_NV_NUM_NIT_PASSPHRASE=0
    -DEPGE_NV_BAT_NUM_PASSPHRASE=0
    -DEPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES=0
    -DEPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES=0
    -DEPGE_NV_RETURNPATH_CONFIG=1
    -DEPGE_NV_OVERRIDE_REGIONID_FROM_CARD=0
    -DEPGE_NV_NUM_USER_PROFILE=0
    -DEPGE_NV_NUM_STARTUP_SERVICE=1
    -DEPGE_NV_MAX_SEARCH_HISTORY_INFO=5
    -DEPGE_NV_ENABLE_SUBSCRIPTION_EXPIRY=1
    -DEPGE_NV_NUM_UPNP_DEVICE_CFG=1
    -DEPGE_NV_EPG_ADS_CONFIG=1
    -DEPGE_NV_ENABLE_GENERAL_SETTINGS_EX=1
    -DEPGE_NV_ENABLE_ACCOUNT_BALANCE_EX=1
    -DEPGE_NV_MAX_LOW_BALANCE_INFO=1
    -DEPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES=32
    -DEPGE_NV_MAX_DCSS_LNB_INFO=1
    -DEPGE_NV_MAX_ON_SCREEN_LANG=1
    -DEPGE_NV_MAX_NOSIGNAL_DESC_DATA_INFO=1
    -DEPGE_NV_MAX_PERIODIC_REBOOT_INFO=1
    -DEPGE_NV_MAX_CS_PROFILE_INFO=1
    -DEPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG=2
    -DEPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE=1
    -DEPGE_NV_MAX_HDMI_CEC_SETTINGS=1
    -DEPGE_NV_MAX_TRANSPONDER_LIST_UPDATE_VERSION_INFO=1
    # Additional EPGE_NV_* constants (defaulted from nvcfg.h)
    -DEPGE_NV_MAX_GENRE_INFO_LENGTH=0
    -DEPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE=0
    -DEPGE_NV_MAX_AVATAR_FILE_NAME=0
    -DEPGE_NV_MAX_AVATAR_ID=0
    -DEPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH=20
    -DEPGE_NV_MAX_DAI_PAM_LENGTH=256
    -DEPGE_NV_MAX_NUANCE_APPID_SIZE=0
    -DEPGE_NV_MAX_NUANCE_APPKEY_SIZE=0
    -DEPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH=0
    -DEPGE_NV_MAX_HOUSEHOLD_ID_LENGTH=0
    -DEPGE_NV_MAX_WIFI_AP_SSID_SIZE=33
    -DEPGE_NV_MAX_WIFI_AP_PWD_SIZE=64
    -DEPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE=0
    -DEPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE=1
    -DEPGE_NV_MAX_RTN_SIZE=10
    -DEPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH=0
    -DEPGE_NV_MAX_CS_APPLICABLE_PROFILES=0
)

####################
# End of definitions
####################
