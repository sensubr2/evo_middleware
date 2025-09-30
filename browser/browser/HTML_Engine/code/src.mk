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
#  Author       :  Umesh
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define C source files for compiling jscript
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
##############################################################################

COMPONENT_C_FILES:=
COMPONENT_C_FILES+=$(SOURCE_OFFSET)actobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bg_image.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bmalloc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)bpalette.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)brevhndl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)browser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)charset.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)contobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)convert.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)cookies.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)css.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)eventhdl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)events.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fm_bttn.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fm_check.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fm_hddn.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fm_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fm_scale.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fm_text.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)fontman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)form.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)frame.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)graphobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)history.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)hourglas.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)htmlpars.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)htmltag.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)htmltext.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)iframe.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)image.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)javascr.c

ifneq ($(strip $(FEATURE_BDOM)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsddoc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdnlist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdnmap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdnode.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdoc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsevent.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsfmctrl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsfmentr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsform.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsglob.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jshistry.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsimage.c

ifneq ($(strip $(FEATURE_IVG)), unused)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsivg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsivgbm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsivgcd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsivgcs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsivgpo.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsivgup.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)jskeybd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jslink.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jslocatn.c

ifneq (,$(filter used,$(strip $(FEATURE_IP_SUPPORT)) $(strip $(FEATURE_PSTN_CALLBACK))))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsmodem.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsnav.c
ifeq (used,$(strip $(FEATURE_CMAF_2_0)))
ifeq (used, $(strip $(FEATURE_JVM_FOR_CMAF)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsblink.c
endif
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsnbsocimp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsrcvr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsscreen.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jssienq.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jssievnt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jssocimp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jssound.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsvod.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jswindow.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsxtv.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)layout.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)link.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)linkelem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)marquee.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)page.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)payload.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)sndclip.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)table.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)timer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)trigger.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)video.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsAppmgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsApp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsMasterApp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsOffheader.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsofflineAppMsg.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsAppStrtConfig.c

#ifdef FEATURE_XMLDOM_PARSER
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsxmldomdoc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsxmldomnlist.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsxmldomnmap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsxmldomnode.c
#endif

###################
# End of Makefile #
###################
