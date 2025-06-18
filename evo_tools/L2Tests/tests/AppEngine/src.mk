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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of "*.c" & "*.cpp" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SRC_FILE_OFFSET                        Offset from the source location
#
###############################################################################

set( SOURCE_FILES
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ofs.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/remotebook.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/biss.c
	${SRC_FILE_OFFSET}/code/AppEngine/code/appbase.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/client.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appinit.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/dcssprgm.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/usermonitoring.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/bmail.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/clearnvram.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/diagnostics.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/si/extevtsearch.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/girgit.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/hidef.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ip.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/keyboard.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/l2vbidi.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/l2vligat.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/l2vshape.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/language.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/leddisplaycontroller.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/networksearch.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/parental.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/pinman.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/pluggabledevice.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ppcparams.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/session.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/purchase.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/storage/storage.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/storage/storageutilinit.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/sevensegmentdisplay.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/simonitoring.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/states.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/stream.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_configparser.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_init.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_native.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_render.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_app.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_anim.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemui/code/systemui_util.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/systemuiif.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/system.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/textrev.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/videoguard.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/itvevent.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/xtvappengclient.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/context.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mutex/appeng_mutex.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/data2ird.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/forcetune.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appmgrimpl.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/transportstream.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/corestubs.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/appmedia.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appmgrmedia.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/wifi.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/adssubst.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/si/dvbsim_new.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mhcclient/mhcclient.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/imagecaching.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/autostandby.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/cmc_util.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtvmanrec.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtvsignup.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtvseries.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtvpush.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/xtvappinit.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/eitschscanstore.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/frontpanel.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/swdownload.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ledfrontpanel.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/frontpanel_utils.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/pmm.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtveim.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtvsim.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/booking/xtvrcm.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/xtvreviewbuffer.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/xtvcontrol.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/remoteaction.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/gimadapter.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/gimadapterfilesystem.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/httpclient/http_client.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/httpclient/cloud_sync.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/httpclient/device_activation.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appe_sysutil.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/xtvpluggabledevice.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/player.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/playerbase.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ppm_client/code/ppm.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ppm_client/code/ppm_session.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ppm_client/code/ppm_metadata.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/ppm_client/code/ppm_requestor.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appcacheutil.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appurcm.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/mediaplayer.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/mpliveagent.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/playervod.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/mpvodagent.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/mphttpagent.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/uplayerclient.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/uplayerclientinit.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/mediaplayer/code/streamstate_new.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/httpserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/packagedapp.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/filemgr.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/crash_handler.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/preintottapputils/code/preintottapputil.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/preintottapputils/code/preintottapp.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/commercialicon.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/appengrpc.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/appbaseserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/appengrpcserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/autostandbyserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/dvbeimserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/dvbsimserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/hidefserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/networksearchserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/networksearchserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/serverlistener.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/storageserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/streamstateserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/systemserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/transportstreamserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/videoguardserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/diagnosticsserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/contextserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/onsimserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/ofsserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/streamserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/wifiserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/mediaplayerserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/preintottappserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/appvodserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/ipserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/frontpanelserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/xtveimserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/xtvsimserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/xtvrcmserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/bmailserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/pinmanserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/playerserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/swdownloadserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/blockedserver.c
    ${SRC_FILE_OFFSET}/code/AppEngine/code/appstate.c
    ${SRC_FILE_OFFSET}/code/AppEngine/appengrpc/server/appurcmserver.c)   
###################
# End of Makefile #
###################
