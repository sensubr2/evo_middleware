/*
	svglistn.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_LISTEN_H_PRIVATE
#define SLIM_WWW_SVG_LISTEN_H_PRIVATE

#include <slim/libcore.h>
#include <slim/private/www/ml/svg/svg.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

enum {
	SLIM_SVG_LISTENER_TYPE_A,
	SLIM_SVG_LISTENER_TYPE_DOM,
	SLIM_SVG_LISTENER_TYPE_FOCUS,
	SLIM_SVG_LISTENER_TYPE_POINTER,
	SLIM_SVG_LISTENER_TYPES,
};

struct TSVGListenerItem_ {
	slim_int  fType; /* SLIM_SVG_LISTENER_TYPE_A or ... */
	TSVGScope fOwner;
	union {
		struct {
			slim_pix fContext;
		} A;
#ifdef SLIM_CONFIG_SVG_USE_DOM
		struct {
			slim_int fLang;
			slim_int fHandleTypeID;
			slim_int fObjType;

			slim_opaque fObject;
		} DOM;
#endif
	} u;
};
typedef struct TSVGListenerItem_ TSVGListenerItem;

typedef TTree TSVGListenerBag;

#define TSVGListenerBag_NewRoot(self) TTree_NewItem(self, 1)
#define TSVGListenerBag_NewItemBase(self) TTree_NewItem(self, sizeof(TSVGListenerItem))
#define TSVGListenerBag_DeleteItem(self, pix) TTree_Remove(self, pix)
#define TSVGListenerBag_LockItem(self, pix) ((TSVGListenerItem *) TTree_LockItem(self, pix))
#define TSVGListenerBag_UnlockItem(self, pix) TTree_UnlockItem(self, pix)
#define TSVGListenerBag_LocateItem(self, pix) ((TSVGListenerItem *) TTree_LocateItem(self, pix))
#define TSVGListenerBag_UnlocateItem(self, pix) TTree_UnlocateItem(self, pix)
#define TSVGListenerBag_Chain(self, root, item) TTree_ChainChildLast(self, root, item)
#define TSVGListenerBag_FirstItem(self, root) TTree_FirstChild(self, root)
#define TSVGListenerBag_NextItem(self, item) TTree_Next(self, item)

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif

