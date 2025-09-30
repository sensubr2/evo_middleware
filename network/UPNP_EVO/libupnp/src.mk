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

COMPONENT_C_FILES:=upnp/port/evolution/upnp_port.c
COMPONENT_C_FILES+=upnp/src/api/upnpapi.c
COMPONENT_C_FILES+=upnp/src/api/upnpdebug.c
COMPONENT_C_FILES+=upnp/src/api/UpnpString.c
COMPONENT_C_FILES+=upnp/src/api/upnptools.c
COMPONENT_C_FILES+=upnp/src/gena/gena_device.c
COMPONENT_C_FILES+=upnp/src/gena/gena_ctrlpt.c
COMPONENT_C_FILES+=upnp/src/gena/gena_callback2.c
COMPONENT_C_FILES+=upnp/src/genlib/client_table/client_table.c
COMPONENT_C_FILES+=upnp/src/genlib/miniserver/miniserver.c
COMPONENT_C_FILES+=upnp/src/genlib/net/http/httpparser.c
COMPONENT_C_FILES+=upnp/src/genlib/net/http/httpreadwrite.c
COMPONENT_C_FILES+=upnp/src/genlib/net/http/parsetools.c
COMPONENT_C_FILES+=upnp/src/genlib/net/http/statcodes.c
COMPONENT_C_FILES+=upnp/src/genlib/net/http/webserver.c
COMPONENT_C_FILES+=upnp/src/genlib/net/uri/uri.c
COMPONENT_C_FILES+=upnp/src/genlib/net/sock.c
COMPONENT_C_FILES+=upnp/src/genlib/service_table/service_table.c
COMPONENT_C_FILES+=upnp/src/genlib/util/membuffer.c
COMPONENT_C_FILES+=upnp/src/genlib/util/strintmap.c
COMPONENT_C_FILES+=upnp/src/genlib/util/upnp_timeout.c
COMPONENT_C_FILES+=upnp/src/genlib/util/util.c
COMPONENT_C_FILES+=upnp/src/soap/soap_common.c
COMPONENT_C_FILES+=upnp/src/soap/soap_ctrlpt.c
COMPONENT_C_FILES+=upnp/src/soap/soap_device.c
COMPONENT_C_FILES+=upnp/src/ssdp/ssdp_ctrlpt.c
COMPONENT_C_FILES+=upnp/src/ssdp/ssdp_device.c
COMPONENT_C_FILES+=upnp/src/ssdp/ssdp_server.c
COMPONENT_C_FILES+=upnp/src/urlconfig/urlconfig.c
COMPONENT_C_FILES+=upnp/src/uuid/md5.c
COMPONENT_C_FILES+=upnp/src/uuid/sysdep.c
COMPONENT_C_FILES+=upnp/src/uuid/uuid.c
COMPONENT_C_FILES+=upnp/src/inet_pton.c
COMPONENT_C_FILES+=upnp/src/win_dll.c
COMPONENT_C_FILES+=ixml/src/attr.c
COMPONENT_C_FILES+=ixml/src/document.c
COMPONENT_C_FILES+=ixml/src/element.c
COMPONENT_C_FILES+=ixml/src/ixml.c
COMPONENT_C_FILES+=ixml/src/ixmlmembuf.c
COMPONENT_C_FILES+=ixml/src/ixmlparser.c
COMPONENT_C_FILES+=ixml/src/node.c
COMPONENT_C_FILES+=ixml/src/nodeList.c
COMPONENT_C_FILES+=ixml/src/namedNodeMap.c
COMPONENT_C_FILES+=ixml/src/ixmldebug.c
COMPONENT_C_FILES+=threadutil/src/FreeList.c
COMPONENT_C_FILES+=threadutil/src/LinkedList.c
COMPONENT_C_FILES+=threadutil/src/ThreadPool.c
COMPONENT_C_FILES+=threadutil/src/TimerThread.c





###################
# End of Makefile #
###################

