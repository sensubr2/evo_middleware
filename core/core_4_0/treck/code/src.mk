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
##############################################################################

ifeq ($(APP), harmg4)

COMPONENT_C_FILES:=tripifac.c

else

COMPONENT_C_FILES:=socket.c
COMPONENT_C_FILES+=trinit.c
COMPONENT_C_FILES+=trsockrb.c
COMPONENT_C_FILES+=trsockex.c
COMPONENT_C_FILES+=trudp.c
COMPONENT_C_FILES+=trip.c
COMPONENT_C_FILES+=tripfrag.c
COMPONENT_C_FILES+=tricmp.c
COMPONENT_C_FILES+=trigmp.c
COMPONENT_C_FILES+=trroute.c
COMPONENT_C_FILES+=trlock.c
COMPONENT_C_FILES+=trtimer.c
COMPONENT_C_FILES+=trbuffer.c
COMPONENT_C_FILES+=trarp.c
COMPONENT_C_FILES+=trether.c
COMPONENT_C_FILES+=trindrv.c
COMPONENT_C_FILES+=trloop.c
COMPONENT_C_FILES+=trdevice.c
COMPONENT_C_FILES+=trtcp.c
COMPONENT_C_FILES+=trtcpopt.c
COMPONENT_C_FILES+=trsheap.c
COMPONENT_C_FILES+=trrip.c
COMPONENT_C_FILES+=trtransp.c
COMPONENT_C_FILES+=traccept.c
COMPONENT_C_FILES+=traddarp.c
COMPONENT_C_FILES+=traddgw.c
COMPONENT_C_FILES+=traddmhm.c
COMPONENT_C_FILES+=traddsrt.c
COMPONENT_C_FILES+=trbind.c
COMPONENT_C_FILES+=trblckst.c
COMPONENT_C_FILES+=trbndnck.c
COMPONENT_C_FILES+=trbootui.c
COMPONENT_C_FILES+=trclose.c
COMPONENT_C_FILES+=trconn.c
COMPONENT_C_FILES+=trdelarp.c
COMPONENT_C_FILES+=trdelgw.c
COMPONENT_C_FILES+=trdelsrt.c
COMPONENT_C_FILES+=trdevobs.c
COMPONENT_C_FILES+=trdevopt.c
COMPONENT_C_FILES+=trdevxmt.c
COMPONENT_C_FILES+=trdvpool.c
COMPONENT_C_FILES+=trdhcpui.c
COMPONENT_C_FILES+=trdrvbuf.c
COMPONENT_C_FILES+=trfopnif.c
COMPONENT_C_FILES+=trfzbuf.c
COMPONENT_C_FILES+=trgbradd.c
COMPONENT_C_FILES+=trgcompb.c
COMPONENT_C_FILES+=trgetarp.c
COMPONENT_C_FILES+=trgetgw.c
COMPONENT_C_FILES+=trgetip.c
COMPONENT_C_FILES+=trgetmsk.c
COMPONENT_C_FILES+=trgetmtu.c
COMPONENT_C_FILES+=trgifadd.c
COMPONENT_C_FILES+=trgpeer.c
COMPONENT_C_FILES+=trgpppdn.c
COMPONENT_C_FILES+=trgpppip.c
COMPONENT_C_FILES+=trgsocke.c
COMPONENT_C_FILES+=trgsockn.c
COMPONENT_C_FILES+=trgsocko.c
COMPONENT_C_FILES+=trgwaitb.c
COMPONENT_C_FILES+=trgzbuf.c
COMPONENT_C_FILES+=trinetad.c
COMPONENT_C_FILES+=trinetnt.c
COMPONENT_C_FILES+=trinitop.c
COMPONENT_C_FILES+=trioctl.c
COMPONENT_C_FILES+=tripfwcb.c
COMPONENT_C_FILES+=trlisten.c
COMPONENT_C_FILES+=trnetasc.c
COMPONENT_C_FILES+=trntfyif.c
COMPONENT_C_FILES+=trooboff.c
COMPONENT_C_FILES+=trpmtu.c
COMPONENT_C_FILES+=trproxya.c
COMPONENT_C_FILES+=trrawsoc.c
COMPONENT_C_FILES+=trrdwrt.c
COMPONENT_C_FILES+=trreadv.c
COMPONENT_C_FILES+=trrecv.c
COMPONENT_C_FILES+=trrecvfr.c
COMPONENT_C_FILES+=trrecvto.c
COMPONENT_C_FILES+=trrstcon.c
COMPONENT_C_FILES+=trrsvprt.c
COMPONENT_C_FILES+=trscatco.c
COMPONENT_C_FILES+=trscatip.c
COMPONENT_C_FILES+=trscatso.c
COMPONENT_C_FILES+=trselect.c
COMPONENT_C_FILES+=trsend.c
COMPONENT_C_FILES+=trsendfr.c
COMPONENT_C_FILES+=trsendto.c
COMPONENT_C_FILES+=trsetmci.c
COMPONENT_C_FILES+=trsetmtu.c
COMPONENT_C_FILES+=trsetopt.c
COMPONENT_C_FILES+=trshutdn.c
COMPONENT_C_FILES+=trsndtif.c
COMPONENT_C_FILES+=trsock.c
COMPONENT_C_FILES+=trsockcb.c
COMPONENT_C_FILES+=trsockcp.c
COMPONENT_C_FILES+=trsocwlk.c
COMPONENT_C_FILES+=trspnlck.c
COMPONENT_C_FILES+=trspppip.c
COMPONENT_C_FILES+=trssocko.c
COMPONENT_C_FILES+=trwritev.c
COMPONENT_C_FILES+=trxmttsk.c
COMPONENT_C_FILES+=trzrcvfr.c
COMPONENT_C_FILES+=trzrecv.c
COMPONENT_C_FILES+=trzsend.c
COMPONENT_C_FILES+=trzsndto.c
COMPONENT_C_FILES+=trmalloc.c
COMPONENT_C_FILES+=trstrerr.c
COMPONENT_C_FILES+=trrelay.c
COMPONENT_C_FILES+=trppp.c
COMPONENT_C_FILES+=trdialer.c
COMPONENT_C_FILES+=trslip.c
COMPONENT_C_FILES+=trslipop.c
COMPONENT_C_FILES+=trbtdhcp.c
COMPONENT_C_FILES+=trbootp.c
COMPONENT_C_FILES+=trdhcp.c
COMPONENT_C_FILES+=trtelntd.c
COMPONENT_C_FILES+=trtftp.c
COMPONENT_C_FILES+=trping.c
COMPONENT_C_FILES+=trreallo.c
COMPONENT_C_FILES+=trtest.c
COMPONENT_C_FILES+=trucos.c
COMPONENT_C_FILES+=trdebug.c
COMPONENT_C_FILES+=trtask.c
ifeq ($(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT), used)
COMPONENT_C_FILES+=tripifac_co_if.c
else
COMPONENT_C_FILES+=tripifac.c
endif
COMPONENT_C_FILES+=trdnscl.c
COMPONENT_C_FILES+=trpppdrv.c
COMPONENT_C_FILES+=trdcmdrv.c
COMPONENT_C_FILES+=tragent.c
COMPONENT_C_FILES+=trapi.c
COMPONENT_C_FILES+=trdes.c
COMPONENT_C_FILES+=trll.c
COMPONENT_C_FILES+=trlocal.c
COMPONENT_C_FILES+=trm2vars.c
COMPONENT_C_FILES+=trmain.c
COMPONENT_C_FILES+=trv2c_v3.c
COMPONENT_C_FILES+=trv3init.c
COMPONENT_C_FILES+=trv3util.c
COMPONENT_C_FILES+=trv3vars.c
COMPONENT_C_FILES+=trvars.c
COMPONENT_C_FILES+=trflushr.c
COMPONENT_C_FILES+=stbdsnmp.c
COMPONENT_C_FILES+=stbd_var.c
COMPONENT_C_FILES+=hmac.c
COMPONENT_C_FILES+=mime.c
COMPONENT_C_FILES+=snmpsend.c
COMPONENT_C_FILES+=trsnmpca.c
ifeq ($(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT), used)
COMPONENT_C_FILES+=trethdrv_co_if.c
else
COMPONENT_C_FILES+=trethdrv.c
endif
COMPONENT_C_FILES+=trstubs.c
COMPONENT_C_FILES+=ethdiags.c
COMPONENT_C_FILES+=cmdiags.c
COMPONENT_C_FILES+=mormib_l.c
COMPONENT_C_FILES+=mormib_v.c
COMPONENT_C_FILES+=iface_config.c
ifeq ($(FEATURE_JUNGO_USB),used)
COMPONENT_C_FILES+=trcontxt.c
endif

ifeq ($(FEATURE_IP_VOD), used)
COMPONENT_C_FILES+=nds_sock.c
endif

COMPONENT_C_FILES+=trwifidev.c

ifeq ($(FEATURE_MULTIPLE_USB_DONGLES_SUPPORT),used)
COMPONENT_C_FILES+=trusbdonglecnfg.c
endif

ifeq ($(FEATURE_DYNAMIC_RETURNPATH),used)
COMPONENT_C_FILES+=nw_dev_selection.c
endif

ifeq ($(FEATURE_MOCA_SUPPORT),used)
COMPONENT_C_FILES+=trmocadev.c
endif

ifeq ($(FEATURE_BRIDGE_SUPPORT),used)
COMPONENT_C_FILES+=trbridgedev.c
endif

endif
###################
# End of Makefile #
###################

