/*
	libwww.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LIBWWW_H_PRIVATE
#define SLIM_LIBWWW_H_PRIVATE

#include <slim/private/www/wwwutil.h>
#include <slim/private/www/style.h>
#include <slim/private/www/xxmlscma.h>
#include <slim/private/www/outline.h>
#include <slim/private/www/css.h>
#include <slim/private/www/nsplugin.h>
#include <slim/private/www/helpapp.h>
#include <slim/private/www/depot.h>
#include <slim/private/www/editor.h>
#include <slim/private/www/layout.h>
#include <slim/private/www/pagemake.h>
#include <slim/private/www/parser.h>
#include <slim/private/www/html.h>
#include <slim/private/www/xmloutln.h>
#ifdef SLIM_CONFIG_USE_TINYHTML
#include <slim/private/www/tinyhtml.h>
#endif
#ifdef SLIM_CONFIG_USE_XML
#include <slim/private/www/xmlparse.h>
#endif
#ifdef SLIM_CONFIG_USE_FEED
#include <slim/private/www/ml/feed/metapmak.h>
#endif
#ifdef SLIM_CONFIG_USE_RDF
#include <slim/private/www/ml/feed/rdf.h>
#endif
#ifdef SLIM_CONFIG_USE_RSS
#include <slim/private/www/ml/feed/rss.h>
#endif
#ifdef SLIM_CONFIG_USE_ATOM
#include <slim/private/www/ml/feed/atom.h>
#endif
#ifdef SLIM_CONFIG_USE_WML
#include <slim/private/www/ml/wml/wml.h>
#endif
#ifdef SLIM_CONFIG_USE_SMIL
#include <slim/private/www/ml/smil/smil.h>
#endif
#include <slim/private/www/txtparse.h>
#include <slim/private/www/viewer.h>
#include <slim/private/www/netdoc.h>
#include <slim/private/www/history.h>
#include <slim/private/www/visit.h>
#include <slim/private/www/command.h>
#include <slim/private/www/conthndl.h>
#ifdef SLIM_CONFIG_USE_PAGESAVE
#include <slim/private/www/pagesave.h>
#endif
#ifdef SLIM_CONFIG_USE_XML
#include <slim/private/www/xhrdoc.h>
#endif
#ifdef SLIM_CONFIG_USE_USERSCRIPT
#include <slim/private/www/usrscr.h>
#endif
#include <slim/private/www/browser.h>
#ifdef SLIM_CONFIG_USE_WML
#include <slim/private/www/ml/wml/wmlctx.h>
#endif
#include <slim/private/www/ptext.h>

SLIM_BEGIN_C_LINKAGE
#include <slim/private/www/wwwp.h>
SLIM_END_C_LINKAGE

#ifdef SLIM_CONFIG_USE_FEED
SLIM_BEGIN_C_LINKAGE
#include <slim/private/www/ml/feed/feedp.h>
SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_FEED */

#ifdef SLIM_CONFIG_USE_SMIL
SLIM_BEGIN_C_LINKAGE
#include <slim/private/www/ml/smil/smilp.h>
SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_SMIL */

#ifdef SLIM_CONFIG_USE_WML
SLIM_BEGIN_C_LINKAGE
#include <slim/private/www/ml/wml/wmlp.h>
SLIM_END_C_LINKAGE
#endif /* SLIM_CONFIG_USE_WML */

#endif

