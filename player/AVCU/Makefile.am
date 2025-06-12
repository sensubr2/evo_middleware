ACLOCAL_AMFLAGS = -I m4
AUTOMAKE_OPTIONS = subdir-objects

pkgconfigdir=$(libdir)/pkgconfig
pkgconfig_DATA=
if API_ONLY
pkgconfig_DATA+=ml_avcu_api.pc
else
pkgconfig_DATA+=ml_avcu_client.pc
pkgconfig_DATA+=ml_avcu_server.pc
endif

configdir=$(datadir)/Fusion/config
config_DATA=
config_DATA+=inc/config/avcu_master_config.xml
config_DATA+=inc/config/avcu_cdm_master_config.xml

lib_LTLIBRARIES=libml_avcu_client.la libml_avcu_server.la
noinst_LTLIBRARIES=

libml_avcuLDFLAGS=
libml_avcuLDFLAGS+=-all-static
libml_avcuLDFLAGS+=@CISCO_LDFLAGS@

libml_avcu_client_la_LDFLAGS=$(libml_avcuLDFLAGS)
libml_avcu_server_la_LDFLAGS=$(libml_avcuLDFLAGS)

pkginclude_HEADERS=
pkginclude_HEADERS+=inc/avcu.h
pkginclude_HEADERS+=inc/avcu_api.h
pkginclude_HEADERS+=inc/avcu_cdm_api.h

# Should list private headers here for creating distributions.
# we're not doing that and it's a rebasing nightmare to keep up to date,
# so we leave noinst_HEADERS blank
noinst_HEADERS=

_version.c: configure.ac Makefile.am Makefile
	@echo "#include <systemitc_common.h>" > $@
	@echo "SYSTEM_STATUS AVCU_GetVersionString( char* buffer ) { sprintf(buffer, \"@PACKAGE_VERSION@\"); return SYSTEMITC_OK; }" >> $@

BUILT_SOURCES=_version.c

libml_avcuCPPFLAGS=@CISCO_CPPFLAGS@
if IP_SECURE_SOCKETS
# use true oss ssl library
libml_avcuCPPFLAGS+=-DUSE_OSS_SSL
endif

if RELEASE
libml_avcuCPPFLAGS+=-DRELEASE
libml_avcuCPPFLAGS+=-DAVCU_RELEASE_BUILD
libml_avcuCPPFLAGS+=-DDIAG_RELEASE
endif

if RELEASE_DBG
libml_avcuCPPFLAGS+=-DRELEASE_DBG
if DIAG_ALL_LEVELS
libml_avcuCPPFLAGS+=-DDIAG_DEBUG
else
libml_avcuCPPFLAGS+=-DDIAG_RELEASE_DBG
endif
libml_avcuCPPFLAGS+=-DSHIM_PARSER_BUILTYPE_DEBUG
endif

if DEBUG
libml_avcuCPPFLAGS+=-DDEBUG
libml_avcuCPPFLAGS+=-DSHIM_PARSER_BUILTYPE_DEBUG
libml_avcuCPPFLAGS+=-DDIAG_DEBUG
endif

#libml_avcuCPPFLAGS+=-DUSE_NDS_HTTP

libml_avcuCPPFLAGS+=-DFUSION_BUILD
libml_avcuCPPFLAGS+=-DDEBUG_BASED_ON_DIAG_API

libml_avcuCPPFLAGS+=-DASF_PARSER
libml_avcuCPPFLAGS+=-DMP4_PARSER
libml_avcuCPPFLAGS+=-DMATROSKA_PARSER
libml_avcuCPPFLAGS+=-DNDS_CUSTOM_PARSERS
libml_avcuCPPFLAGS+=-DPARSER_OUTPUT=PARSER_PACKET
libml_avcuCPPFLAGS+=-DABR_HTTP_CLIENT_ASYNC_SUPPORT

libml_avcuCPPFLAGS+=-DLINT_ERRORS_ONLY=
libml_avcuCPPFLAGS+=-DLINT_RESTORE=

libml_avcuCPPFLAGS+=-I$(srcdir)/inc
libml_avcuCPPFLAGS+=-I$(srcdir)/src/inc
libml_avcuCPPFLAGS+=-I$(srcdir)/src/common
libml_avcuCPPFLAGS+=-I$(srcdir)/src/common/cdm

libml_avcu_client_la_CPPFLAGS=$(libml_avcuCPPFLAGS)
libml_avcu_client_la_CPPFLAGS+=-I$(srcdir)/src/client/inc

libml_avcu_server_la_CPPFLAGS=$(libml_avcuCPPFLAGS)
libml_avcu_server_la_CPPFLAGS+=-I$(srcdir)/src/server/inc
libml_avcu_server_la_CPPFLAGS+=-I$(srcdir)/src/server/inc/cdm
libml_avcu_server_la_CPPFLAGS+=-I$(srcdir)/src/server/av_parser/inc
libml_avcu_server_la_CPPFLAGS+=-I$(srcdir)/src/server/abr_wrapper/inc
libml_avcu_server_la_CPPFLAGS+=-I$(srcdir)/src/server/abr_wrapper/src/inc

nodist_libml_avcu_server_la_SOURCES=_version.c

libml_avcu_server_la_SOURCES=
libml_avcu_server_la_SOURCES+=src/server/inc/avcu_config.h
libml_avcu_server_la_SOURCES+=src/server/inc/avcu_common.h
libml_avcu_server_la_SOURCES+=src/server/inc/avcu_http.h
libml_avcu_server_la_SOURCES+=src/server/inc/avcu_mem.h
libml_avcu_server_la_SOURCES+=src/server/avcu_api.c
libml_avcu_server_la_SOURCES+=src/server/avcu_server_common.c
libml_avcu_server_la_SOURCES+=src/server/avcu_server_ipc.c
libml_avcu_server_la_SOURCES+=src/server/fusion/src/avcu_mem.c
libml_avcu_server_la_SOURCES+=src/server/fusion/src/avcu_config.c
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_clearkey.hpp
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_config.h
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_decrypter.hpp
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_mem.h
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_server.h
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_server_ipc.h
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_statemachine.hpp
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_keytable.h
libml_avcu_server_la_SOURCES+=src/server/inc/cdm/avcu_cdm_json.h
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_api.c
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_config.c
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_mem.c
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_server_ipc.c
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_clearkey.cpp
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_decrypter.cpp
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_decrypter_factory.cpp
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_server.cpp
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_statemachine.cpp
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_keytable.c
libml_avcu_server_la_SOURCES+=src/server/cdm_server/avcu_cdm_json.c
# Remove this under BR build for now
#libml_avcu_server_la_SOURCES+=src/server/fusion/src/avcu_http.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/inc/parser_debug.h
libml_avcu_server_la_SOURCES+=src/server/av_parser/inc/av_parser.h
libml_avcu_server_la_SOURCES+=src/server/av_parser/inc/matroska.h
libml_avcu_server_la_SOURCES+=src/server/av_parser/inc/av_codec.h
libml_avcu_server_la_SOURCES+=src/server/av_parser/inc/av_parser_priv.h
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/av_parser.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/av_parser_priv.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/av_parser_codec.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/asf.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/mp4.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/matroska.c
libml_avcu_server_la_SOURCES+=src/server/av_parser/src/ffmpeg_wraper.c
libml_avcu_server_la_SOURCES+=src/common/avcu_common.c
libml_avcu_server_la_SOURCES+=src/common/avcu_ipc_common.c
libml_avcu_server_la_SOURCES+=src/common/cdm/avcu_cdm_common.h
libml_avcu_server_la_SOURCES+=src/common/cdm/avcu_cdm_ipc_common.c
libml_avcu_server_la_SOURCES+=src/common/cdm/avcu_cdm_ipc_common.h
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_circular_buffer.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_dm.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_http_manager.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_http_request_scheduler.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_playback_controller.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_session.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_stream_selector.cpp
libml_avcu_server_la_SOURCES+=src/server/abr_wrapper/src/abr_wrapper_worker_controller.cpp

libml_avcu_client_la_SOURCES=
libml_avcu_client_la_SOURCES+=src/client/avcu_client_ipc.h
libml_avcu_client_la_SOURCES+=src/client/avcu_client_api.c
libml_avcu_client_la_SOURCES+=src/client/avcu_client_ipc.c
libml_avcu_client_la_SOURCES+=src/client/cdm_client/avcu_cdm_client_api.c
libml_avcu_client_la_SOURCES+=src/client/cdm_client/avcu_cdm_client_ipc.c
libml_avcu_client_la_SOURCES+=src/client/cdm_client/avcu_cdm_client_ipc.h
libml_avcu_client_la_SOURCES+=src/common/avcu_common.c
libml_avcu_client_la_SOURCES+=src/common/avcu_ipc_common.c
libml_avcu_client_la_SOURCES+=src/common/cdm/avcu_cdm_common.h
libml_avcu_client_la_SOURCES+=src/common/cdm/avcu_cdm_ipc_common.c
libml_avcu_client_la_SOURCES+=src/common/cdm/avcu_cdm_ipc_common.h
