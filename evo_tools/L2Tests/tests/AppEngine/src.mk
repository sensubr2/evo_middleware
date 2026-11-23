#############################################################################
#  Copyright (c) 2025  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling L2 tests
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" & "*.cpp" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SRC_FILE_OFFSET                        Offset from the source location
#
###############################################################################

set( SOURCE_FILES
    # Core files always compiled
    ${SRC_FILE_OFFSET}/AppEngine/code/ofs.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appbase.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appinit.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appstate.c
    ${SRC_FILE_OFFSET}/AppEngine/code/biss.c
    ${SRC_FILE_OFFSET}/AppEngine/code/clearnvram.c
    ${SRC_FILE_OFFSET}/AppEngine/code/client.c
    ${SRC_FILE_OFFSET}/AppEngine/code/girgit.c
    ${SRC_FILE_OFFSET}/AppEngine/code/hdmicec.c
    ${SRC_FILE_OFFSET}/AppEngine/code/keyboard.c
    ${SRC_FILE_OFFSET}/AppEngine/code/l2vbidi.c
    ${SRC_FILE_OFFSET}/AppEngine/code/l2vligat.c
    ${SRC_FILE_OFFSET}/AppEngine/code/l2vshape.c
    ${SRC_FILE_OFFSET}/AppEngine/code/language.c
    ${SRC_FILE_OFFSET}/AppEngine/code/leddisplaycontroller.c
    ${SRC_FILE_OFFSET}/AppEngine/code/networksearch.c
    ${SRC_FILE_OFFSET}/AppEngine/code/parental.c
    ${SRC_FILE_OFFSET}/AppEngine/code/pinman.c
    ${SRC_FILE_OFFSET}/AppEngine/code/pluggabledevice.c
    ${SRC_FILE_OFFSET}/AppEngine/code/purchase.c
    ${SRC_FILE_OFFSET}/AppEngine/code/storage/storage.c
    ${SRC_FILE_OFFSET}/AppEngine/code/storage/storageutilinit.c
    ${SRC_FILE_OFFSET}/AppEngine/code/sevensegmentdisplay.c
    ${SRC_FILE_OFFSET}/AppEngine/code/simonitoring.c
    ${SRC_FILE_OFFSET}/AppEngine/code/states.c
    ${SRC_FILE_OFFSET}/AppEngine/code/system.c
    ${SRC_FILE_OFFSET}/AppEngine/code/textrev.c
    ${SRC_FILE_OFFSET}/AppEngine/code/videoguard.c
    ${SRC_FILE_OFFSET}/AppEngine/code/fpmonitor.c
    ${SRC_FILE_OFFSET}/AppEngine/code/itvevent.c
    ${SRC_FILE_OFFSET}/AppEngine/code/xtvappengclient.c
    ${SRC_FILE_OFFSET}/AppEngine/code/context.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mutex/appeng_mutex.c
    ${SRC_FILE_OFFSET}/AppEngine/code/data2ird.c
    ${SRC_FILE_OFFSET}/AppEngine/code/forcetune.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appmgrimpl.c
    ${SRC_FILE_OFFSET}/AppEngine/code/transportstream.c
    ${SRC_FILE_OFFSET}/AppEngine/code/corestubs.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appmgrmedia.c
    ${SRC_FILE_OFFSET}/AppEngine/code/usermonitoring.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtvmanrec.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtvsignup.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtvseries.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtvpush.c
    ${SRC_FILE_OFFSET}/AppEngine/code/xtvappinit.c
    ${SRC_FILE_OFFSET}/AppEngine/code/eitschscanstore.c
    ${SRC_FILE_OFFSET}/AppEngine/code/frontpanel.c
    ${SRC_FILE_OFFSET}/AppEngine/code/swdownload.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ledfrontpanel.c
    ${SRC_FILE_OFFSET}/AppEngine/code/frontpanel_utils.c
    ${SRC_FILE_OFFSET}/AppEngine/code/pmm.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtveim.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtvsim.c
    ${SRC_FILE_OFFSET}/AppEngine/code/booking/xtvrcm.c
    ${SRC_FILE_OFFSET}/AppEngine/code/remoteaction.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/dvbeim.c
    ${SRC_FILE_OFFSET}/AppEngine/code/sdbmadapter.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/skippedservice.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/dvbsim.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/onsim.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/onstore.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/favourites.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/blocked.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/profile.c
    ${SRC_FILE_OFFSET}/AppEngine/code/si/extevtsearch.c
    
    ${SRC_FILE_OFFSET}/AppEngine/code/si/servicequery.c
    ${SRC_FILE_OFFSET}/AppEngine/code/caservicemapping.c

    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/stream.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/appmedia.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/player.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/playerbase.c
    ${SRC_FILE_OFFSET}/AppEngine/code/commercialicon.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_configparser.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_init.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_native.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_render.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_app.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_anim.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemui/code/systemui_util.c
    ${SRC_FILE_OFFSET}/AppEngine/code/systemuiif.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/xtvreviewbuffer.c
    
    # gRPC server files - always compiled
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/appengrpc.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/appbaseserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/appengrpcserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/autostandbyserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/pmmserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/dvbeimserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/dvbsimserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/hidefserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/networksearchserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/serverlistener.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/storageserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/streamstateserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/systemserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/transportstreamserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/videoguardserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/diagnosticsserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/contextserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/onsimserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/ofsserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/streamserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/wifiserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/mediaplayerserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/preintottappserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/appvodserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/ipserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/frontpanelserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/xtveimserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/xtvsimserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/xtvrcmserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/bmailserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/pinmanserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/playerserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/swdownloadserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/blockedserver.c
    ${SRC_FILE_OFFSET}/AppEngine/appengrpc/server/appurcmserver.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/mediaplayer.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/mpliveagent.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/playervod.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/mpvodagent.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/mphttpagent.c
    
    # Feature-dependent files (now included unconditionally for L2 testing)
    ${SRC_FILE_OFFSET}/AppEngine/code/remotebook.c
    ${SRC_FILE_OFFSET}/AppEngine/code/dcssprgm.c
    ${SRC_FILE_OFFSET}/AppEngine/code/hidef.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ip.c
    ${SRC_FILE_OFFSET}/AppEngine/code/bmail.c
    ${SRC_FILE_OFFSET}/AppEngine/code/wifi.c
    ${SRC_FILE_OFFSET}/AppEngine/code/adssubst.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mhcclient/mhcclient.c
    ${SRC_FILE_OFFSET}/AppEngine/code/imagecaching.c
    ${SRC_FILE_OFFSET}/AppEngine/code/autostandby.c
    ${SRC_FILE_OFFSET}/AppEngine/code/cmc_util.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ppcparams.c
    ${SRC_FILE_OFFSET}/AppEngine/code/session.c
    ${SRC_FILE_OFFSET}/AppEngine/code/gimadapter.c
    ${SRC_FILE_OFFSET}/AppEngine/code/gimadapterfilesystem.c
    ${SRC_FILE_OFFSET}/AppEngine/code/xtvpluggabledevice.c
    ${SRC_FILE_OFFSET}/AppEngine/code/filemgr.c
    ${SRC_FILE_OFFSET}/AppEngine/code/crash_handler.c
    ${SRC_FILE_OFFSET}/AppEngine/code/packagedapp.c
    ${SRC_FILE_OFFSET}/AppEngine/code/preintottapputils/code/preintottapputil.c
    ${SRC_FILE_OFFSET}/AppEngine/code/preintottapputils/code/preintottapp.c
    ${SRC_FILE_OFFSET}/AppEngine/code/periodicreboot.c
    ${SRC_FILE_OFFSET}/AppEngine/code/xtvcontrol.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appcacheutil.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appurcm.c
    ${SRC_FILE_OFFSET}/AppEngine/code/mediaplayer/code/streamstate.c
    ${SRC_FILE_OFFSET}/AppEngine/code/httpserver.c
    ${SRC_FILE_OFFSET}/AppEngine/code/httpclient/http_client.c
    ${SRC_FILE_OFFSET}/AppEngine/code/httpclient/cloud_sync.c
    ${SRC_FILE_OFFSET}/AppEngine/code/httpclient/device_activation.c
    ${SRC_FILE_OFFSET}/AppEngine/code/appe_sysutil.c
    ${SRC_FILE_OFFSET}/AppEngine/code/channelsegmentation/code/channelsegmentation.c
    # These adapters include the real sources; only state reset/event entry is test-specific.
    ${CMAKE_CURRENT_SOURCE_DIR}/csprofile_test_support.c
    ${CMAKE_CURRENT_SOURCE_DIR}/cscampaign_test_support.c
    ${CMAKE_CURRENT_SOURCE_DIR}/csacquisition_test_support.c
    ${SRC_FILE_OFFSET}/AppEngine/code/channelsegmentation/code/csutil.c
    ${SRC_FILE_OFFSET}/AppEngine/code/diagnostics.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ppm_client/code/ppm.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ppm_client/code/ppm_session.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ppm_client/code/ppm_metadata.c
    ${SRC_FILE_OFFSET}/AppEngine/code/ppm_client/code/ppm_requestor.c

    ${SRC_FILE_OFFSET}/AppEngine/code/uplayerclientinit.c
    ${SRC_FILE_OFFSET}/AppEngine/code/metadata/code/mdm.c
    ${SRC_FILE_OFFSET}/AppEngine/code/metadata/code/mdm_util.c
    ${SRC_FILE_OFFSET}/AppEngine/code/metadata/code/dataretriever.c
    ${SRC_FILE_OFFSET}/AppEngine/code/recommendations/code/recommendations.c
    ${SRC_FILE_OFFSET}/AppEngine/code/recommendations/code/owrdatabase.c
    ${SRC_FILE_OFFSET}/AppEngine/code/recommendations/code/owrparser.c
    ${SRC_FILE_OFFSET}/AppEngine/code/statengineinit.c
    ${SRC_FILE_OFFSET}/AppEngine/code/subscribermanagement.c
    )

###################
# End of Makefile #
###################
