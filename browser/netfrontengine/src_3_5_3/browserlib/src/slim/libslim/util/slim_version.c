/*
	slim_version.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/private/version.h>

void
slim_get_lib_versions(TVersionInfo *out_vers)
{
	slim_core_get_version(&out_vers[SLIM_VERSION_ID_CORE]);
	slim_codec_get_version(&out_vers[SLIM_VERSION_ID_CODEC]);
	slim_inet_get_version(&out_vers[SLIM_VERSION_ID_INET]);
	slim_www_get_version(&out_vers[SLIM_VERSION_ID_WWW]);
#ifdef SLIM_CONFIG_USE_XML
	slim_xml_get_version(&out_vers[SLIM_VERSION_ID_XML]);
#endif
}

