/*
	netdoc.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_NETDOC_H_PRIVATE
#define SLIM_WWW_NETDOC_H_PRIVATE

#ifndef SLIM_TOKEN_NSURI_H
#include <slim/private/token/nsuri.h>
#endif

SLIM_BEGIN_C_LINKAGE

/*                  */
/* network document */
/*                  */

#define SLIM_NETDOC_DONE						0x00000001	/* must be equal to SLIM_POLL_DONEBIT */
#define SLIM_NETDOC_ERROR						0x00000002	/* must be equal to SLIM_POLL_SIGBIT */
#define SLIM_NETDOC_USED						0x00000004
#define SLIM_NETDOC_ALTALLOC					0x00000008
#define SLIM_NETDOC_SCRIPT_RUNNING				0x00000010
#define SLIM_NETDOC_WRITEOPEN					0x00000020
#define SLIM_NETDOC_DOWRITECLOSE				0x00000040
#define SLIM_NETDOC_PARTIALPARSE				0x00000100 /* for replace element */
#define SLIM_NETDOC_WAIT_RESTART				0x00000400
#define SLIM_NETDOC_SPECULATIVE_PARSE			0x00000800
#define SLIM_NETDOC_DOMHTML_SUPPORTED			0x00001000
#define SLIM_NETDOC_DOM_SUPPORTED				0x00002000
#define SLIM_NETDOC_REWIND						0x00004000
#define SLIM_NETDOC_DOCWRITE_SUPPORTED			0x00008000 /* for document.open(), write(), close() */
#define SLIM_NETDOC_DOMXHTML_SUPPORTED			0x00010000 /* for DOM APIs that only allowed in XHTML */

/* TNetDoc::fReplaceType */
#define SLIM_NETDOC_REPLACE_WHERE_INNER		0x00000000
#define SLIM_NETDOC_REPLACE_WHERE_OUTER		0x00000001
#define SLIM_NETDOC_REPLACE_WHERE_BEFOREBEGIN	0x00000002
#define SLIM_NETDOC_REPLACE_WHERE_AFTERBEGIN	0x00000003
#define SLIM_NETDOC_REPLACE_WHERE_BEFOREEND		0x00000004
#define SLIM_NETDOC_REPLACE_WHERE_AFTEREND		0x00000005
#define SLIM_NETDOC_REPLACE_WHERE_MASK		0x0000000f

#ifndef SLIM_NETDOC_MAX_EVALUATORS
#define SLIM_NETDOC_MAX_EVALUATORS	4
#endif

#define SLIM_NETDOC_NTFY_TYPE_START		0x00000000
#define SLIM_NETDOC_NTFY_TYPE_TIDY		0x00000001
#define SLIM_NETDOC_NTFY_TYPE_PARSE		0x00000002
#define SLIM_NETDOC_NTFY_TYPE_CHAIN		0x00000003
#define SLIM_NETDOC_NTFY_TYPE_UNCHAIN	0x00000004
#define SLIM_NETDOC_NTFY_TYPE_MODIFY	0x00000005
#define SLIM_NETDOC_NTFY_TYPE_REMOVE	0x00000006
#define SLIM_NETDOC_NTFY_TYPE_MASK		0x0000000f

#define SLIM_NETDOC_NTFY_NODE_DOC		0x00000000
#define SLIM_NETDOC_NTFY_NODE_ELEM		0x00000010
#define SLIM_NETDOC_NTFY_NODE_TEXT		0x00000020
#define SLIM_NETDOC_NTFY_NODE_PI		0x00000030
#define SLIM_NETDOC_NTFY_NODE_ATTR		0x00000040
#define SLIM_NETDOC_NTFY_NODE_MASK		0x000000f0

#define SLIM_NETDOC_NTFY_DOC_START		(SLIM_NETDOC_NTFY_NODE_DOC|SLIM_NETDOC_NTFY_TYPE_START)
#define SLIM_NETDOC_NTFY_DOC_TIDY		(SLIM_NETDOC_NTFY_NODE_DOC|SLIM_NETDOC_NTFY_TYPE_TIDY)
#define	SLIM_NETDOC_NTFY_ELEM_PARSE		(SLIM_NETDOC_NTFY_NODE_ELEM|SLIM_NETDOC_NTFY_TYPE_PARSE)
#define	SLIM_NETDOC_NTFY_ELEM_CHAIN		(SLIM_NETDOC_NTFY_NODE_ELEM|SLIM_NETDOC_NTFY_TYPE_CHAIN)
#define	SLIM_NETDOC_NTFY_ELEM_UNCHAIN	(SLIM_NETDOC_NTFY_NODE_ELEM|SLIM_NETDOC_NTFY_TYPE_UNCHAIN)
#define	SLIM_NETDOC_NTFY_TEXT_PARSE		(SLIM_NETDOC_NTFY_NODE_TEXT|SLIM_NETDOC_NTFY_TYPE_PARSE)
#define	SLIM_NETDOC_NTFY_TEXT_CHAIN		(SLIM_NETDOC_NTFY_NODE_TEXT|SLIM_NETDOC_NTFY_TYPE_CHAIN)
#define	SLIM_NETDOC_NTFY_TEXT_UNCHAIN	(SLIM_NETDOC_NTFY_NODE_TEXT|SLIM_NETDOC_NTFY_TYPE_UNCHAIN)
#define	SLIM_NETDOC_NTFY_TEXT_MODIFY	(SLIM_NETDOC_NTFY_NODE_TEXT|SLIM_NETDOC_NTFY_TYPE_MODIFY)
#define	SLIM_NETDOC_NTFY_PI_PARSE		(SLIM_NETDOC_NTFY_NODE_PI|SLIM_NETDOC_NTFY_TYPE_PARSE)
#define	SLIM_NETDOC_NTFY_PI_CHAIN		(SLIM_NETDOC_NTFY_NODE_PI|SLIM_NETDOC_NTFY_TYPE_CHAIN)
#define	SLIM_NETDOC_NTFY_PI_UNCHAIN		(SLIM_NETDOC_NTFY_NODE_PI|SLIM_NETDOC_NTFY_TYPE_UNCHAIN)
#define SLIM_NETDOC_NTFY_PI_MODIFY		(SLIM_NETDOC_NTFY_NODE_PI|SLIM_NETDOC_NTFY_TYPE_MODIFY)
#define	SLIM_NETDOC_NTFY_ATTR_MODIFY	(SLIM_NETDOC_NTFY_NODE_ATTR|SLIM_NETDOC_NTFY_TYPE_MODIFY)
#define	SLIM_NETDOC_NTFY_ATTR_REMOVE	(SLIM_NETDOC_NTFY_NODE_ATTR|SLIM_NETDOC_NTFY_TYPE_REMOVE)

/* virus flag */
#define SLIM_NETDOC_HAS_VIRUS			0x00000001
#define SLIM_NETDOC_SUPPRESS_DETECTVIRUS	0x00000002
#define SLIM_NETDOC_POSTED_DETECTVIRUS		0x00000004
#define SLIM_NETDOC_POSTED_VIRUSCHKLOG		0x00000008
#define SLIM_NETDOC_DONE_VIRUSCHK		0x00000010
#define SLIM_NETDOC_SET_CHARSET			0x00000020

#define TNetDoc_SetBaseURL(self, url) (((self)->fBaseURL ? TURLString_Delete((self)->fBaseURL) : (void)0), (self)->fBaseURL = (url)) 

#define TNetDoc_NotifyMetainfoPool(self, type, pix)				\
	(((self)->fNotifyMetainfoPoolProc == slim_nil) ? slim_true	\
	 : (*(self)->fNotifyMetainfoPoolProc)((self),(type),(pix)))

/* method */
#define TNetDoc_BaseURL(self)	((self)->fBaseURL ? (self)->fBaseURL : TContent_URL((self)->fContent))
#define TNetDoc_BaseTarget(self)	((self)->fBaseTarget)
#define TNetDoc_PageOutline(self) (&(self)->fPageOutline)
#define TNetDoc_BrowserPane(self) ((self)->fNetDocChain->fPane)
#define TNetDoc_PageDepot(self) (&(self)->fNetDocChain->fPane->fPageDepot)
#define TNetDoc_BrowserWindow(self) ((self)->fNetDocChain->fPane->fBrowserWindow)
#define TNetDoc_IsStarted(self) (TContentParser_IsStarted(&(self)->fContentParserStore.uContentParser))

#define TNetDoc_AppendChildNode(self, parent, start, end, invoker) (TNetDoc_InsertBeforeNode((self),(parent),slim_pix_nil,(start),(end),(invoker)))

/* network document chain */

#define TNetDocChain_SetBrowserPane(self, aux) ((self)->fPane = (aux))
#define TNetDocChain_BrowserPane(self) ((self)->fPane)

typedef slim_bool (*TNetDoc_RegisterScriptListenerProc)(TNetDoc *self, slim_pix in_outline_pix);
#define TNetDoc_ImportNode(self, in_src_netdoc, in_pix, in_deep, out_pix) TNetDoc_ImportNodeX((self), (in_src_netdoc), (in_pix), (in_deep), (out_pix), (slim_nil))

SLIM_END_C_LINKAGE

#endif
