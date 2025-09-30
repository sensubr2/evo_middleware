/*
	libwww.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBWWW_H
#define SLIM_LIBWWW_H

#ifndef SLIM_LIBCORE_H
#include <slim/libcore.h>
#endif

#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#ifndef SLIM_LIBCODEC_H
#include <slim/libcodec.h>
#endif

#ifdef SLIM_CONFIG_USE_XML
#include <slim/libxml.h>
#endif /* SLIM_CONFIG_USE_XML */

#undef SLIM_API
#define SLIM_API SLIM_DLLIMPORT

#include <slim/www/wwwbase.h>
#include <slim/www/wwwutil.h>
#include <slim/www/aws.h>
#include <slim/www/nsplugin.h>
#include <slim/www/xxmlscma.h>
#include <slim/www/outline.h>
#include <slim/www/parser.h>
#include <slim/www/style.h>
#include <slim/www/css.h>
#include <slim/www/depot.h>
#include <slim/www/editor.h>
#include <slim/www/layout.h>
#include <slim/www/pagemake.h>
#include <slim/www/viewer.h>
#include <slim/www/txtparse.h>
#include <slim/www/vwrparse.h>
#include <slim/www/html.h>
#include <slim/www/xmloutln.h>
#ifdef SLIM_CONFIG_USE_TINYHTML
#include <slim/www/tinyhtml.h>
#endif
#ifdef SLIM_CONFIG_USE_XML
#include <slim/www/xmlparse.h>
#endif
#ifdef SLIM_CONFIG_USE_FEED
#include <slim/www/ml/feed/metapmak.h>
#endif
#ifdef SLIM_CONFIG_USE_RDF
#include <slim/www/ml/feed/rdf.h>
#endif
#ifdef SLIM_CONFIG_USE_RSS
#include <slim/www/ml/feed/rss.h>
#endif
#ifdef SLIM_CONFIG_USE_ATOM
#include <slim/www/ml/feed/atom.h>
#endif
#ifdef SLIM_CONFIG_USE_WML
#include <slim/www/ml/wml/wml.h>
#endif
#ifdef SLIM_CONFIG_USE_SMIL
#include <slim/www/ml/smil/smil.h>
#endif
#include <slim/www/vwrpmake.h>
#include <slim/www/ptext.h>
#include <slim/www/netdoc.h>
#ifdef SLIM_CONFIG_USE_PAGESAVE
#include <slim/www/pagesave.h>
#endif
#include <slim/www/conthndl.h>
#include <slim/www/helpapp.h>
#include <slim/www/history.h>
#include <slim/www/visit.h>
#include <slim/www/command.h>
#include <slim/www/pref.h>
#ifdef SLIM_CONFIG_USE_OFFSCREEN
#include <slim/liboffsc.h>
#endif
#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#endif
#ifdef SLIM_CONFIG_USE_XML
#include <slim/www/xhrdoc.h>
#endif
#ifdef SLIM_CONFIG_USE_USERSCRIPT
#include <slim/www/usrscr.h>
#endif
#include <slim/www/browser.h>
#ifdef SLIM_CONFIG_USE_WML
#include <slim/www/ml/wml/wmlctx.h>
#endif
#ifdef SLIM_CONFIG_USE_CANVAS
#include <slim/www/canvas.h>
#endif
#ifdef SLIM_CONFIG_USE_GEOLOCATION
#include <slim/www/geolocation.h>
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
#include <slim/www/webstorage.h>
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */

SLIM_BEGIN_C_LINKAGE
#include <slim/www/wwwp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_CONFIG_USE_FEED
SLIM_BEGIN_C_LINKAGE
#include <slim/www/ml/feed/feedp.h>
SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_FEED */

#ifdef SLIM_CONFIG_USE_SMIL
SLIM_BEGIN_C_LINKAGE
#include <slim/www/ml/smil/smilp.h>
SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_SMIL */

#ifdef SLIM_CONFIG_USE_WML
SLIM_BEGIN_C_LINKAGE
#include <slim/www/ml/wml/wmlp.h>
SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_WML */

#ifdef SLIM_BUILDING_LIBRARIES
#include <slim/private/libwww.h>
#endif

#undef SLIM_API
#define SLIM_API SLIM_DLLEXPORT

#endif

