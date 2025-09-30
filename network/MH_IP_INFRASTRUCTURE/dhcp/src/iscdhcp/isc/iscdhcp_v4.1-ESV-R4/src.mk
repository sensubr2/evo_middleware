#############################################################################
#  Copyright (c) 2012  : NDS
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
#  Description  :  Script to define C source files for compiling itvmgr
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
##############################################################################

## Means that these files must NOT be included.
# Means that these files can be included if needed.

COMPONENT_C_FILES :=
COMPONENT_C_FILES += src/client/clparse.c
COMPONENT_C_FILES += src/client/dhc6.c
COMPONENT_C_FILES += src/client/dhclient.c

COMPONENT_C_FILES += src/common/alloc.c
COMPONENT_C_FILES += src/common/bpf.c
COMPONENT_C_FILES += src/common/comapi.c
COMPONENT_C_FILES += src/common/conflex.c
COMPONENT_C_FILES += src/common/ctrace.c
COMPONENT_C_FILES += src/common/discover.c
COMPONENT_C_FILES += src/common/dispatch.c
COMPONENT_C_FILES += src/common/dlpi.c
COMPONENT_C_FILES += src/common/dns.c
COMPONENT_C_FILES += src/common/ethernet.c
COMPONENT_C_FILES += src/common/execute.c
COMPONENT_C_FILES += src/common/fddi.c
COMPONENT_C_FILES += src/common/heap.c
COMPONENT_C_FILES += src/common/icmp.c
COMPONENT_C_FILES += src/common/inet.c
COMPONENT_C_FILES += src/common/lpf.c
COMPONENT_C_FILES += src/common/memory.c
COMPONENT_C_FILES += src/common/nit.c
COMPONENT_C_FILES += src/common/options.c
COMPONENT_C_FILES += src/common/packet.c
COMPONENT_C_FILES += src/common/parse.c
COMPONENT_C_FILES += src/common/print.c
COMPONENT_C_FILES += src/common/raw.c
COMPONENT_C_FILES += src/common/resolv.c
COMPONENT_C_FILES += src/common/socket.c
COMPONENT_C_FILES += src/common/tables.c
COMPONENT_C_FILES += src/common/tr.c
COMPONENT_C_FILES += src/common/tree.c
COMPONENT_C_FILES += src/common/upf.c

#COMPONENT_C_FILES += src/dhcpctl/callback.c
#COMPONENT_C_FILES += src/dhcpctl/cltest.c
#COMPONENT_C_FILES += src/dhcpctl/dhcpctl.c
#COMPONENT_C_FILES += src/dhcpctl/omshell.c
#COMPONENT_C_FILES += src/dhcpctl/remote.c

COMPONENT_C_FILES += src/dst/base64.c
COMPONENT_C_FILES += src/dst/dst_api.c
COMPONENT_C_FILES += src/dst/dst_support.c
COMPONENT_C_FILES += src/dst/hmac_link.c
COMPONENT_C_FILES += src/dst/md5_dgst.c
COMPONENT_C_FILES += src/dst/prandom.c

ifeq (DHCP_DEACTIVATE_MINIRES,$(filter DHCP_DEACTIVATE_MINIRES,$(PROJECT_DEFINES)))	
COMPONENT_C_FILES += src/minires/ns_date.c
COMPONENT_C_FILES += src/minires/ns_name.c
COMPONENT_C_FILES += src/minires/ns_parse.c
COMPONENT_C_FILES += src/minires/ns_samedomain.c
COMPONENT_C_FILES += src/minires/ns_sign.c
COMPONENT_C_FILES += src/minires/ns_verify.c
COMPONENT_C_FILES += src/minires/res_comp.c
COMPONENT_C_FILES += src/minires/res_findzonecut.c
COMPONENT_C_FILES += src/minires/res_init.c
COMPONENT_C_FILES += src/minires/res_mkquery.c
COMPONENT_C_FILES += src/minires/res_mkupdate.c
COMPONENT_C_FILES += src/minires/res_query.c
COMPONENT_C_FILES += src/minires/res_send.c
COMPONENT_C_FILES += src/minires/res_sendsigned.c
COMPONENT_C_FILES += src/minires/res_update.c
endif


## Some files have been renamed in order not to be in conflict with files with same names.
COMPONENT_C_FILES += src/omapip/omapip_alloc.c
COMPONENT_C_FILES += src/omapip/array.c
COMPONENT_C_FILES += src/omapip/auth.c
COMPONENT_C_FILES += src/omapip/buffer.c
COMPONENT_C_FILES += src/omapip/connection.c
COMPONENT_C_FILES += src/omapip/convert.c
COMPONENT_C_FILES += src/omapip/omapip_dispatch.c
COMPONENT_C_FILES += src/omapip/errwarn.c
COMPONENT_C_FILES += src/omapip/generic.c
COMPONENT_C_FILES += src/omapip/handle.c
COMPONENT_C_FILES += src/omapip/omapip_hash.c
COMPONENT_C_FILES += src/omapip/inet_addr.c
COMPONENT_C_FILES += src/omapip/iscprint.c
COMPONENT_C_FILES += src/omapip/listener.c
COMPONENT_C_FILES += src/omapip/message.c
COMPONENT_C_FILES += src/omapip/mrtrace.c
COMPONENT_C_FILES += src/omapip/protocol.c
COMPONENT_C_FILES += src/omapip/result.c
COMPONENT_C_FILES += src/omapip/support.c
#COMPONENT_C_FILES += src/omapip/test.c
COMPONENT_C_FILES += src/omapip/toisc.c
COMPONENT_C_FILES += src/omapip/trace.c

#COMPONENT_C_FILES += src/relay/dhcrelay.c

#COMPONENT_C_FILES += src/server/bootp.c
#COMPONENT_C_FILES += src/server/class.c
#COMPONENT_C_FILES += src/server/confpars.c
#COMPONENT_C_FILES += src/server/db.c
#COMPONENT_C_FILES += src/server/ddns.c
#COMPONENT_C_FILES += src/server/dhcp.c
#COMPONENT_C_FILES += src/server/dhcpd.c
#COMPONENT_C_FILES += src/server/dhcpleasequery.c
#COMPONENT_C_FILES += src/server/dhcpv6.c
#COMPONENT_C_FILES += src/server/failover.c
#COMPONENT_C_FILES += src/server/mdb.c
#COMPONENT_C_FILES += src/server/mdb6.c
#COMPONENT_C_FILES += src/server/omapi.c
#COMPONENT_C_FILES += src/server/salloc.c
#COMPONENT_C_FILES += src/server/stables.c

#COMPONENT_C_FILES += src/iscdhcp_helpers/curl_parsedate.c
COMPONENT_C_FILES += src/iscdhcp_helpers/iscdhcp_dhcp.c
COMPONENT_C_FILES += src/iscdhcp_helpers/iscdhcp_memman.c
#COMPONENT_C_FILES += src/iscdhcp_helpers/iscdhcp_systemtime.c
#COMPONENT_C_FILES += src/iscdhcp_helpers/iscdhcp_systemutil_md5.c
COMPONENT_C_FILES += src/iscdhcp_helpers/iscdhcp_diag.c

ifeq (,$(filter DHCP_DEACTIVATE_NPF,$(PROJECT_DEFINES)))	
COMPONENT_C_FILES += src/iscdhcp_helpers/iscdhcp_npf.c
endif

# include some c files of this component for the MISRA check (not open source files)
COMPONENT_LINT_C_FILES:=
#COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/curl_parsedate.c
COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/iscdhcp_dhcp.c
COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/iscdhcp_memman.c
#COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/iscdhcp_systemtime.c
#COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/iscdhcp_systemutil_md5.c
COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/iscdhcp_diag.c

ifeq (,$(filter DHCP_DEACTIVATE_NPF,$(PROJECT_DEFINES)))
COMPONENT_LINT_C_FILES+=src/iscdhcp_helpers/iscdhcp_npf.c
endif

##include all the C files for the GCOV check (developped by NDS)
COMPONENT_GCOV_C_FILES:=
#COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/curl_parsedate.c
COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/iscdhcp_dhcp.c
COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/iscdhcp_memman.c
#COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/iscdhcp_systemtime.c
#COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/iscdhcp_systemutil_md5.c
COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/iscdhcp_diag.c

ifeq (,$(filter DHCP_DEACTIVATE_NPF,$(PROJECT_DEFINES)))		
COMPONENT_GCOV_C_FILES+=src/iscdhcp_helpers/iscdhcp_npf.c
endif

###################
# End of Makefile #
###################
