#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
###############################################################################

LOCAL_MSG:= "************In  AppEngine_files *************"
    $(call WARNING, LOCAL_MSG)
ifeq ($(strip $(FEATURE_CHINESE_INPUT_METHOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/ChinesePinyinAPI.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/ChinesePinyinDataStructures.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/ChinesePinyinOSSupport.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/ChinesePinyinTrie.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/ChinesePinyinTrieFileOps.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/ChinesePinyinTrieNodeOps.c
ifeq (used, $(strip $(CUNIT_FRAME_WORK)))
ifeq (used, $(strip $(FEATURE_CHINESE_INPUT_METHOD_UT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/test/ChinesePinyinTestCase.c      #enable this line if you need to perform unit tests
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinyin/src/PinyinTest.c
endif
endif
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)ofs.c

ifeq ($(strip $(FEATURE_LUMINOSITY_CONTROL)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)luminosity.c
endif

ifeq ($(strip $(FEATURE_CHANNEL_SUBSCRIPTION)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)caservicemapping.c
endif

ifeq ($(strip $(FEATURE_REMOTE_BOOKING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)remotebook.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)biss.c

ifeq ($(strip $(FEATURE_ADVANCE_SEARCH)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/advsearch.c

endif

ifeq ($(strip $(FEATURE_AZ_SEARCH)), used)
	COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/azlisting.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)appbase.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appinit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appstate.c

ifeq ($(strip $(FEATURE_QR_ENCODING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)millershuffle.c
endif

ifeq ($(strip $(FEATURE_DCSS_REPROGRAMMING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dcssprgm.c
endif

ifeq ($(strip $(FEATURE_CABLE_VOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/appvod.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrimplvod.c
else
ifeq ($(strip $(FEATURE_IP_VOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/appvod.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrimplvod.c
else
ifeq ($(strip $(FEATURE_IP_MS_VOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/appvod.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrimplvod.c
endif
endif
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)usermonitoring.c
ifeq ($(strip $(FEATURE_BMAIL)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bmail.c
endif

ifeq ($(strip $(FEATURE_HEP_BILL_ON_VIEW)), used)
ifneq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/dataretriever.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)billonview.c
endif

ifeq ($(strip $(FEATURE_CAM)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cam.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)clearnvram.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)diagnostics.c

ifneq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/dvbeim.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/extevtsearch.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)girgit.c

ifeq ($(FEATURE_HDSUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hidef.c
endif

ifeq ($(strip $(FEATURE_IP_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ip.c
endif

ifeq ($(strip $(FEATURE_MOCA_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)moca/code/moca.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)keyboard.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)l2vbidi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)l2vligat.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)l2vshape.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)language.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)leddisplaycontroller.c

ifeq ($(strip $(FEATURE_MOSAIC)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/mosaic.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)networksearch.c
ifeq ($(strip $(FEATURE_DV3)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)palatte.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)parental.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pinman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pluggabledevice.c


ifeq ($(strip $(FEATURE_IP_PDL)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ppcparams.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)session.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)purchase.c
ifeq ($(FEATURE_GIRGIT_1_0),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)respool.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)storage/storage.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)storage/storageutilinit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)sevensegmentdisplay.c

ifneq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/servicequery.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)simonitoring.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)states.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/stream.c
ifeq ($(strip $(FEATURE_CONTENT_STREAMING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)uplayerclient.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)uplayerclientinit.c
endif


COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_configparser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_native.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_render.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_app.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_anim.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemui/code/systemui_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)systemuiif.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)system.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)textrev.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)videoguard.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)itvevent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvappengclient.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)context.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)mutex/appeng_mutex.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)data2ird.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)forcetune.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appengver.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrimpl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)transportstream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)corestubs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/appmedia.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appmgrmedia.c
ifeq ($(strip $(FEATURE_WISHLIST)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)wishlist.c
endif

ifeq ($(strip $(FEATURE_WIFI_USB_CLIENT_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)wifi.c
endif

ifeq ($(strip $(FEATURE_WIFI_CLIENT_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)wifi.c
endif

ifeq ($(strip $(FEATURE_WIFI_AP_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)wifi_accesspoint.c
endif

ifeq ($(strip $(FEATURE_BLUETOOTH)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bluetooth.c
endif

ifeq ($(strip $(FEATURE_DAI_SDK)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)adssubst.c
endif

ifeq ($(strip $(IRIS_CLIENT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)adssubst.c
endif

ifeq ($(strip $(FEATURE_SKIPPED_SERVICE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/skippedservice.c
endif

ifeq ($(strip $(FEATURE_EMD_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/dvbsim_new.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/onsim.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/onstore.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/dvbsim.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/favourites.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/blocked.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)si/profile.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)sdbmadapter.c
endif

ifeq ($(strip $(FEATURE_MRDVR_SRS_CLIENT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)srsbookingserver.c
endif

ifeq ($(strip $(FEATURE_UPNP_MEDIASERVER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)remotecdsaction.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)remotesrsaction.c
endif

ifeq ($(strip $(FEATURE_PROXIMITY_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dlna.c
endif

ifeq ($(strip $(FEATURE_MEDIA_EXTENDER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dlna.c
endif

ifeq ($(strip $(FEATURE_MR_DVR_CLIENT)), used)
ifneq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/dataretriever.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dlna.c
endif

ifeq ($(strip $(FEATURE_MR_DVR_SERVER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dlna.c
endif

ifeq ($(strip $(FEATURE_DRM_ABR_VOD)), used)
ifneq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/dataretriever.c
endif
endif

ifeq ($(strip $(FEATURE_RICH_METADATA_STORAGE_IN_DISK)), used)
ifneq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/dataretriever.c
endif
endif

ifeq ($(strip $(FEATURE_GROUP_PROP_IN_HDD)), used)
ifneq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/dataretriever.c
endif
endif

ifeq (used, $(strip $(FEATURE_MHC_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mhcclient/mhcclient.c
endif


ifeq (used, $(strip $(FEATURE_ONEWAY_RECOMMENDATIONS)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/recommendations/code/recommendations.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/recommendations/code/owrdatabase.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/recommendations/code/owrparser.c

endif
#Search history needs to be implemented properly for EMD=ON builds. Falling back to legacy history implementation until then.
ifeq ($(strip $(FEATURE_GLOBAL_SEARCH)), used)
	ifneq (used, $(strip $(FEATURE_EMD_SUPPORT)))
		ifneq (used, $(strip $(FEATURE_VOD_PHASE3)))
			COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/globalsearch.c
		else
			COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/globalsearch_new.c
		endif
		COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/gssearch.c
		COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/gsautocomplete.c
		COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/gshistory.c
		COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/gsutil.c
		COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/gsresultmap.c
	else
		COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/globalsearch_new.c
        COMPONENT_C_FILES+=$(SOURCE_OFFSET)/globalsearch/code/gshistory.c
	endif
endif

ifeq ($(strip $(FEATURE_RICH_METADATA)), used)
ifneq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/mdm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/metadata/code/mdm_util.c
endif
endif

ifeq ($(strip $(FEATURE_METADATA_IMAGE_CACHING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)imagecaching.c
endif

ifeq (IP, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)imagecaching.c
else
ifeq (BROADCAST, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)imagecaching.c
endif
endif

ifeq ($(strip $(FEATURE_AUTO_STANDBY)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)autostandby.c
endif

ifeq ($(strip $(FEATURE_GLOBAL_SEARCH)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_RICH_METADATA)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_METADATA_IMAGE_CACHING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq (IP, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq (BROADCAST, $(strip $(FEATURE_CHANNEL_LOGO)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_UPNP_REMOTE_UI_SERVICE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_VWS_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_UPNP_MEDIARENDERER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_UPNP_MEDIASERVER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
else
ifeq ($(strip $(FEATURE_LEGACY_VSOAPI_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cmc_util.c
endif
endif
endif
endif
endif
endif
endif
endif
endif
endif

ifeq ($(strip $(FEATURE_CONTENT_USER_RATING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)upm.c
else
ifeq ($(strip $(FEATURE_NPVR_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)upm.c
else
ifeq ($(strip $(FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)upm.c
endif
endif
endif

ifeq ($(strip $(FEATURE_ENABLE_ABR_SESSION_MANAGEMENT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)upm.c
endif

ifeq ($(strip $(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)upm.c
endif

ifeq ($(strip $(FEATURE_MULTI_OFFER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)offer.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvmanrec.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvsignup.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvseries.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvpush.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvappinit.c

ifeq ($(strip $(FEATURE_CABLESCAN)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cablescan.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)eitschscanstore.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)frontpanel.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)swdownload.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ledfrontpanel.c
ifeq ($(strip $(FEATURE_VFD_FRONTPANEL)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)vfdfrontpanel.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)frontpanel_utils.c
ifeq ($(FEATURE_HOUSEKEEPING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)housekeeping.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pmm.c
ifeq ($(strip $(FEATURE_AUTO_FAVOURITES)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)autofav.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtveim.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvsim.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvrcm.c

ifeq ($(strip $(BOX_TYPE)), xtv)
ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/ipcreviewbuffer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ipccontrol.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/xtvreviewbuffer.c
endif
endif

ifneq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvcontrol.c
endif

ifeq ($(strip $(FEATURE_HEADEND_PURCHASE_HISTORY)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hephistoryparser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hephistory.c
endif

ifeq ($(strip $(FEATURE_REMOTEDIAG_PANORAMA)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)remotediag.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)remoteaction.c

ifeq ($(strip $(FEATURE_UPNP_MEDIARENDERER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)remotercsaction.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)remoteavtaction.c
endif

ifeq ($(strip $(FEATURE_SYNC_AND_GO)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)session.c
endif

ifeq (used, $(strip $(FEATURE_PVR_FOLDER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)booking/xtvtag.c
endif

ifeq (used, $(strip $(FEATURE_AMS)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)amsdata.c
endif

ifeq (used, $(strip $(FEATURE_GIRGIT_MANAGER)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)gimadapter.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)gimadapterfilesystem.c
endif

ifeq ($(strip $(FEATURE_PROMO_EX_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)promoinfo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)promostore.c
endif

ifeq ($(strip $(FEATURE_GPRS_PROXIMITY)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)gprs.c
endif

ifeq (used, $(strip $(FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)switchback.c
endif

ifeq (used, $(strip $(FEATURE_TIME_BASED_BLOCK)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)timebasedblock.c
endif

ifeq ($(strip $(ENABLE_UPNP_CLIENT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)upnp/upnpclient.c
endif

ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
ifeq ($(strip $(FEATURE_OPEN_APP_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)dlna.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)mgwclient/mgwclient.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpclient/http_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appe_sysutil.c
endif
endif

ifeq (used, $(strip $(FEATURE_MGW_IPC_SW_DLD_SERVER_SUPPORT)))
ifeq (used, $(strip $(FEATURE_DISK_SPINDOWN)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)pmm_mgw.c
endif
endif

ifeq (on, $(strip $(ALIGN_WITH_OVP)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpclient/http_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpclient/cloud_sync.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpclient/device_activation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appe_sysutil.c
endif

ifeq (used, $(strip $(FEATURE_REPORT_STB_PUBLIC_IP)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpclient/http_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)subscribermanagement.c
endif

ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
ifeq ($(strip $(FEATURE_JVM_FOR_CMAF)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)evojvm_dbus_adaptor/evojvm_dbus_server.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)evojvm_dbus_init.cpp
endif
endif

ifeq ($(strip $(FEATURE_THIRDPARTYAPP_DATA)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)thirdpartyapp/thirdpartyapp_server.cpp
endif
#############################################################################
#	Box Type Zapper and FEATURE_USB_XTVLITE are mutually exclusive and pscadapter.c is required in both cases   #
#############################################################################
ifeq ($(BOX_TYPE), zapper)
## pscadapter & dvr files are under LPS. So, do nothing.
else
ifeq (used, $(strip $(FEATURE_XTV_TWO_STEP_INIT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvpluggabledevice.c
endif
ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvpluggabledevice.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvdevicevalidation.c
endif
ifeq (used, $(strip $(FEATURE_HDD_EXTENDER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvpluggabledevice.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvdevicevalidation.c
else
ifneq (,$(filter used,$(FEATURE_EXT2_SUPPORT) $(FEATURE_EXTx_FILESYSTEM_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvpluggabledevice.c
else
ifeq ($(FEATURE_EXT3_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xtvpluggabledevice.c
endif
endif
endif
endif

ifeq ($(strip $(FEATURE_OVERLAY_APP)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)overlayapp.c
endif

ifeq ($(strip $(FEATURE_HBBTV_AIT_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/aithandler.c
endif

ifeq ($(APP), droid)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)memtracer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/droid/code/nativeunittest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/droid/code/metadata.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/droid/code/droidqtest.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/player.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/playerbase.c

ifeq (used, $(strip $(FEATURE_EPG_ADS)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)epgads.c
endif

ifeq ($(strip $(FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)tpsvcaquisition.c
endif

ifeq (used, $(strip $(FEATURE_UNIFIED_PLANNER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppm_client/code/ppm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppm_client/code/ppm_session.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppm_client/code/ppm_metadata.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ppm_client/code/ppm_requestor.c
ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appcacheutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)appurcm.c
endif
endif

ifeq (used, $(strip $(ENGINE_ENABLE_MEDIAPLAYER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/mediaplayer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/mpliveagent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/playervod.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/mpvodagent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/mphttpagent.c
endif

ifeq (used, $(strip $(ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)uplayerclient.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)uplayerclientinit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/streamstate_new.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/streamstate.c
endif

ifeq (used, $(strip $(FEATURE_CONTENT_PREDICTION)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/mediaplayer/code/prediction.c
endif

ifeq (used, $(strip $(FEATURE_HTTP_SERVER)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)httpserver.c
endif

ifeq ($(strip $(FEATURE_SECTION_FILTER_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)sectionfilter.c
endif

ifeq ($(strip $(FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)xdebug.c
endif

ifeq ($(BUILD_UNIT_TEST), yes)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/../test/stubs/bootupscreen.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/../test/stubs/api_cmm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/../test/stubs/engine_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/../test/stubs/apippm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/../test/stubs/urcm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/../test/stubs/unit_test_stubs.c
endif


ifeq ($(FEATURE_GENIE_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/geniesupport/code/geniesupport.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)droid_fileopr.c
endif

ifeq ($(strip $(FEATURE_APPSTORE)), used)
ifeq ($(strip $(FEATURE_OPEN_APP_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)packagedapp.c
endif
endif

ifeq (used, $(strip $(FEATURE_IXTV)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)interactivebook.c
endif

ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)filemgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)crash_handler.c
endif

ifeq (used, $(strip $(FEATURE_RF_RCU_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)rf4ce.c
endif

ifeq (used, $(strip $(FEATURE_VOICE_RECOGNITION)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/voice/code/voicerecognition.c
endif

ifeq ($(FEATURE_NETFLIX_APP), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/netflixutils/code/netflix_vgcdrm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/netflixutils/code/netflixutil.c
endif

ifeq ($(FEATURE_PRE_INTEGRATED_OTT_APPS), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)preintottapputils/code/preintottapputil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)preintottapputils/code/preintottapp.c
endif

ifeq ($(FEATURE_USB_MEDIAPLAYBACK_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)devicecontentlisting.c
endif

ifeq (used, $(strip $(FEATURE_GENERIC_QR_CODE_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)qrcode.c
endif

ifeq (used, $(strip $(FEATURE_VOICE_COMMAND)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/voice/code/voicecommand.c
endif

ifeq (used, $(strip $(FEATURE_VOICE_ASSISTANT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/voice/code/voiceassistant.c
endif

ifeq (used, $(strip $(FEATURE_RF4CE_OTA)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)swupdate.c
endif

ifeq (used, $(strip $(FEATURE_REMOTE_QUICKSET)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/rcuconfig/code/rcuconfig.c
endif

ifeq (used, $(strip $(FEATURE_SYSTEM_HISTORY)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)syshistory.c
endif

ifeq (used, $(strip $(FEATURE_HMC_NWMGR_SUPPORTED)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/app_hmc_nwmgr.c
endif

ifeq (used, $(strip $(EPGENGINE_CONFIG_STATISTIC_ENGINE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/statengineinit.c
endif

ifeq (used, $(strip $(FEATURE_SYSTEM_HEALTH_REPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/systemreport.c
endif

ifeq (used, $(strip $(FEATURE_TEVEL_SENSOR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ddadata.c
endif

ifeq ($(BLINK), on)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/browser_utils.c
endif

ifeq (used, $(strip $(FEATURE_PERIODIC_REBOOT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/periodicreboot.c
endif

ifeq (used, $(strip $(FEATURE_FP_MONITORING)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fpmonitor.c
endif

ifeq (used, $(strip $(FEATURE_CHANNEL_SEGMENTATION)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)channelsegmentation/code/channelsegmentation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)channelsegmentation/code/csprofile.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)channelsegmentation/code/cscampaign.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)channelsegmentation/code/csacquisition.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)channelsegmentation/code/csutil.c
endif

ifeq (used, $(strip $(FEATURE_HDMI_CEC_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hdmicec.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/commercialicon.c

###################
# End of Makefile #
###################
