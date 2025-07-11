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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/applistener.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/audcntrl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/audio.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/cookie.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/coreapp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/corefile.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/coremain.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/environt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/graphobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/services.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/stillpln.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/svc_enq.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/video.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/OSDPlane.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/awt/font.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/awt/ndstoolkit.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/appmgr/natapplication.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animimg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/davinci.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/multifont.c

ifeq ($(strip $(FEATURE_GRAPHICS_DV2)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/stubs_dv2.c
endif

ifeq ($(strip $(FEATURE_IFCC)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/asyncdecode_ifcc.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/asyncdecode.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/natplane.c

ifeq ($(strip $(FEATURE_ANIMAGIK)), used)
ifeq ($(strip $(FEATURE_ANIMAGIK_VERSION)), 3)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativeabstractanimation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativeanimator.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativebasicanimation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativedelayedanimation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativeloopanimation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativeparallelanimation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/nativesequentialanimation.c
endif
endif

ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
ifneq ($(strip $(FEATURE_STANDARD_JNI)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/animation/native3danimation.c
endif
endif


ifeq ($(strip $(FEATURE_3D_UI_ENGINE)), MALI)
ifneq ($(strip $(FEATURE_STANDARD_JNI)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/natscene.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/natscenemanager.c
endif
endif


COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/deliverydescriptor/natdeliverydescriptor.c

ifneq ($(strip $(FEATURE_BDOM)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/dom/dom.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/event/eventman.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/fontman/fontman.c

ifneq ($(strip $(FEATURE_IVG)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ivg/ams.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ivg/bm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ivg/cd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ivg/cs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ivg/po.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ivg/up.c
endif


ifeq ($(strip $(FEATURE_SECTION_FILTER_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/sectionfilter/natsectionfilter.c
endif

ifeq ($(FEATURE_IXTV),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/iXTV/ixtv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/iXTV/xtvsi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/si/natsi.c
endif

ifeq ($(FEATURE_DYNAMIC_CLASS_LOADING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/lang/natclassloader.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/net/rpath.c

ifeq ($(FEATURE_IP_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/ip/natip.c
endif

ifeq ($(FEATURE_MOCA_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/moca/natmoca.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/rtctimer/natrtctimer.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/service/group.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/service/pg_srch.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/service/prog_grp.c


COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/text/bidi.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/util/util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/util/avstream.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/catalog.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/vodplayr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/vod2player.c

ifeq ($(strip $(FEATURE_CABLE_VOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/cablenit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/voddiagnostics.c
else
ifeq ($(strip $(FEATURE_IP_VOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/cablenit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/voddiagnostics.c
else
ifeq ($(strip $(FEATURE_IP_MS_VOD)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/cablenit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/vod/voddiagnostics.c
endif
endif
endif

ifeq ($(strip $(FEATURE_BLUETOOTH)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/bluetooth/natbluetooth.c
endif

ifeq ($(strip $(FEATURE_DAI_SDK)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/adssubst/natadssubst.c
endif

ifeq ($(strip $(IRIS_CLIENT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/adssubst/natadssubst.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/pluggable/device/natpluggabledevice.c
ifeq ($(strip $(FEATURE_USB_MEDIAPLAYBACK_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/pluggable/content/natdevicecontent.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/pluggable/device/natxtvdevicevalidation.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/pluggable/device/micdevice/natmicdevice.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/pnp/pnp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/pnp/natpnp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/wifi/natwifi.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/softwaredownload/natswdwld.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/stream/natcorestream.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/frontpaneldisplay.c

ifeq ($(strip $(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/videooutputgroup.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/oig/natoig.c

# Presently natdlna is not JNI standardized, so compile out from unit tests.
ifneq ($(strip $(BUILD_UNIT_TEST)), yes)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/dlna/natdlna.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/media/natmedia.c

ifeq ($(strip $(FEATURE_APPSTORE)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/appstore/appstore.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/karoakemanager/natkaraokeman.c

ifeq ($(strip $(BUILD_UNIT_TEST)), yes)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/junitjni.c
endif

ifeq ($(strip $(FEATURE_GAMESENGINE)), used)
include $(SOURCE_OFFSET)/com/nds/core/gamesengine/src.mk
endif

ifeq ($(strip $(FEATURE_DV3_IMAGE_LOGGER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/daVinci/logger/imagelogger.c
endif

ifeq ($(strip $(FEATURE_RF_RCU_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/rf4ce/natrf4ce.c
endif

ifeq ($(strip $(FEATURE_VOICE_RECOGNITION)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/voice/natvoicerecognition.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/voice/natvoiceinjection.c
endif
ifeq ($(strip $(FEATURE_GENERIC_QR_CODE_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/qrcode/natqrcode.c
endif

ifeq ($(strip $(FEATURE_DCSS_REPROGRAMMING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/dcss/natdcssprgm.c
endif

ifeq ($(strip $(FEATURE_VOICE_COMMAND)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/voice/natvoicecommand.c
endif

ifeq ($(strip $(FEATURE_VOICE_ASSISTANT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/voice/natvoiceassistant.c
endif

ifeq ($(strip $(FEATURE_RF4CE_OTA)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/softwareupdate/natsoftwareupdate.c
endif

ifeq ($(strip $(FEATURE_ONEWAY_RECOMMENDATIONS)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/core/mostvieweduserdata.c
endif

###################
# End of Makefile #
###################
