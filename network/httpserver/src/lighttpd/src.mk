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
COMPONENT_C_FILES += src/array.c
COMPONENT_C_FILES += src/bitset.c
COMPONENT_C_FILES += src/buffer.c
COMPONENT_C_FILES += src/chunk.c
COMPONENT_C_FILES += src/configfile-glue.c
COMPONENT_C_FILES += src/configfile.c
##COMPONENT_C_FILES += src/configparser.c
COMPONENT_C_FILES += src/connections-glue.c
COMPONENT_C_FILES += src/connections.c
COMPONENT_C_FILES += src/crc32.c
COMPONENT_C_FILES += src/curl_parsedate.c
COMPONENT_C_FILES += src/data_array.c
COMPONENT_C_FILES += src/data_config.c
COMPONENT_C_FILES += src/data_count.c
COMPONENT_C_FILES += src/data_fastcgi.c
COMPONENT_C_FILES += src/data_integer.c
COMPONENT_C_FILES += src/data_string.c
COMPONENT_C_FILES += src/etag.c
COMPONENT_C_FILES += src/fdevent.c
COMPONENT_C_FILES += src/fdevent_freebsd_kqueue.c
COMPONENT_C_FILES += src/fdevent_libev.c
COMPONENT_C_FILES += src/fdevent_linux_sysepoll.c
COMPONENT_C_FILES += src/fdevent_poll.c
COMPONENT_C_FILES += src/fdevent_select.c
COMPONENT_C_FILES += src/fdevent_solaris_devpoll.c
COMPONENT_C_FILES += src/fdevent_solaris_port.c
COMPONENT_C_FILES += src/http-header-glue.c
COMPONENT_C_FILES += src/http_auth.c
COMPONENT_C_FILES += src/http_chunk.c
COMPONENT_C_FILES += src/inet_ntop_cache.c
COMPONENT_C_FILES += src/joblist.c
COMPONENT_C_FILES += src/keyvalue.c
##COMPONENT_C_FILES += src/lemon.c
##COMPONENT_C_FILES += src/lempar.c
##COMPONENT_C_FILES += src/lighttpd-angel.c
COMPONENT_C_FILES += src/lighttpd_httpserver.c
COMPONENT_C_FILES += src/lighttpd_memman.c
COMPONENT_C_FILES += src/lighttpd_systemutil_md5.c
COMPONENT_C_FILES += src/lighttpd_systemtime.c
COMPONENT_C_FILES += src/log.c
COMPONENT_C_FILES += src/md5.c
#COMPONENT_C_FILES += src/mod_access.c
#COMPONENT_C_FILES += src/mod_accesslog.c
COMPONENT_C_FILES += src/mod_alias.c
COMPONENT_C_FILES += src/mod_auth.c
COMPONENT_C_FILES += src/mod_callback.c
#COMPONENT_C_FILES += src/mod_cgi.c
#COMPONENT_C_FILES += src/mod_cml.c
#COMPONENT_C_FILES += src/mod_cml_funcs.c
#COMPONENT_C_FILES += src/mod_cml_lua.c
#COMPONENT_C_FILES += src/mod_compress.c
#COMPONENT_C_FILES += src/mod_dirlisting.c
#COMPONENT_C_FILES += src/mod_evasive.c
#COMPONENT_C_FILES += src/mod_evhost.c
#COMPONENT_C_FILES += src/mod_expire.c
#COMPONENT_C_FILES += src/mod_extforward.c
#COMPONENT_C_FILES += src/mod_fastcgi.c
#COMPONENT_C_FILES += src/mod_flv_streaming.c
#COMPONENT_C_FILES += src/mod_indexfile.c
#COMPONENT_C_FILES += src/mod_magnet.c
#COMPONENT_C_FILES += src/mod_magnet_cache.c
#COMPONENT_C_FILES += src/mod_mysql_vhost.c
COMPONENT_C_FILES += src/mod_proxy.c
#COMPONENT_C_FILES += src/mod_redirect.c
#COMPONENT_C_FILES += src/mod_rewrite.c
#COMPONENT_C_FILES += src/mod_rrdtool.c
#COMPONENT_C_FILES += src/mod_scgi.c
#COMPONENT_C_FILES += src/mod_secure_download.c
#COMPONENT_C_FILES += src/mod_setenv.c
#COMPONENT_C_FILES += src/mod_simple_vhost.c
#COMPONENT_C_FILES += src/mod_skeleton.c
#COMPONENT_C_FILES += src/mod_ssi.c
#COMPONENT_C_FILES += src/mod_ssi_expr.c
#COMPONENT_C_FILES += src/mod_ssi_exprparser.c
COMPONENT_C_FILES += src/mod_staticfile.c
#COMPONENT_C_FILES += src/mod_status.c
#COMPONENT_C_FILES += src/mod_trigger_b4_dl.c
COMPONENT_C_FILES += src/mod_userdir.c
#COMPONENT_C_FILES += src/mod_usertrack.c
#COMPONENT_C_FILES += src/mod_webdav.c
COMPONENT_C_FILES += src/network.c
#COMPONENT_C_FILES += src/network_freebsd_sendfile.c
#COMPONENT_C_FILES += src/network_linux_sendfile.c
COMPONENT_C_FILES += src/network_openssl.c
#COMPONENT_C_FILES += src/network_solaris_sendfilev.c
COMPONENT_C_FILES += src/network_write.c
COMPONENT_C_FILES += src/network_writev.c
COMPONENT_C_FILES += src/plugin.c
#COMPONENT_C_FILES += src/proc_open.c
COMPONENT_C_FILES += src/request.c
COMPONENT_C_FILES += src/response.c
COMPONENT_C_FILES += src/server.c
COMPONENT_C_FILES += src/splaytree.c
COMPONENT_C_FILES += src/stat_cache.c
COMPONENT_C_FILES += src/status_counter.c
COMPONENT_C_FILES += src/stream.c
COMPONENT_C_FILES += src/network_write_no_mmap.c
COMPONENT_C_FILES += src/safe_memclear.c
COMPONENT_C_FILES += src/base64.c

        
# exclude some c files of this component for the MISRA check (open source files)
COMPONENT_LINT_C_FILES := 
COMPONENT_LINT_C_FILES += src/lighttpd_httpserver.c
COMPONENT_LINT_C_FILES += src/lighttpd_memman.c
COMPONENT_LINT_C_FILES += src/lighttpd_systemutil_md5.c
COMPONENT_LINT_C_FILES += src/lighttpd_systemtime.c

##include all the C files for the GCOV check (developped by NDS)
COMPONENT_GCOV_C_FILES :=
COMPONENT_GCOV_C_FILES += src/lighttpd_httpserver.c
COMPONENT_GCOV_C_FILES += src/lighttpd_systemutil_md5.c
COMPONENT_GCOV_C_FILES += src/lighttpd_systemtime.c
COMPONENT_GCOV_C_FILES += src/lighttpd_memman.c

###################
# End of Makefile #
###################
