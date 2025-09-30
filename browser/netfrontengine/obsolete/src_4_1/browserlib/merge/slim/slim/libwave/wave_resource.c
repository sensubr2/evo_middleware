/*
	wave_resource.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>

/* internal data structure */
typedef TSpecArray	TResourceBag;
typedef TArrayVisit	TResourceBagVisit;
#define TResourceBag_Initialize(a,b)		TSpecArray_Initialize((a),(b))
#define TResourceBag_Finalize(a)			TSpecArray_Finalize((a))
#define	TResourceBag_Length(a)				TSpecArray_Length((a))
#define	TResourceBag_First(a)				(0)
#define	TResourceBag_Last(a)				(TSpecArray_Length(a) - 1)
#define	TResourceBag_BeginVisit(a,b,c)		TSpecArray_BeginVisit((a),(b),(c))
#define	TResourceBag_EndVisit(a,b)			TSpecArray_EndVisit((a),(b))
#define	TResourceBag_Nth(a,b)				(b)
#define	TResourceBag_VisitAt(a,b,c)			TSpecArray_VisitAt((a),(b),(c))
#define	TResourceBag_GetItem(a,b,c)			TSpecArray_GetItem((a),(b),(c))
#define	TResourceBag_SetItem(a,b,c)			TSpecArray_SetItem((a),(b),(c))
#define	TResourceBag_Append(a,b)			TSpecArray_Append((a),(b))
#define	TResourceBag_RemoveLast(a)			TSpecArray_RemoveLast((a))

struct TResourceObject_ {
	slim_int fID;
	slim_int fLanguage;
	slim_int fLength;
	slim_byte *fPointer;
};
typedef struct TResourceObject_ TResourceObject;

struct TResourceType_ {
	slim_int fType;
	TResourceBag fObjects;
};
typedef struct TResourceType_ TResourceType;

struct TResource_ {
	slim_int fFlag;
	TResourceBag fResources;
};
typedef struct TResource_ TResource;

/* static functions and macro */
static slim_bool waveResourceFindObject(slim_handle in_handle, slim_int in_type, slim_int in_lang, slim_int in_id, slim_opaque *out_obj, slim_opaque *out_altobj, slim_int *out_length, slim_int *out_byteorder);
static slim_bool waveResourceAddObject(slim_handle in_handle, slim_int in_type, slim_int in_id, slim_int in_lang, slim_opaque in_obj, slim_int in_length);
static slim_int waveResourceEnumObject(slim_handle in_handle, slim_int in_type, slim_int in_lang, slim_int in_id);

#define get32(p) ((*p << 24) | (*(p + 1) << 16) | (*(p + 2) << 8) | (*(p + 3)))
#define	swap32(a) (((a & 0xff) << 24) | ((a & 0xff00) << 8) | ((a >> 8) & 0xff00) | ((a >> 24) & 0xff))
#define swap16(x) (((x & 0xff00) >> 8) | ((x & 0xff) << 8))

#define TResourceChainList_Initialize(l) 		TOpaqueList_Initialize((l))
#define TResourceChainList_Finalize(l)			TOpaqueList_Finalize((l))
#define TResourceChainList_First(l)				TOpaqueList_First((l))
#define TResourceChainList_Next(l, pix)			TOpaqueList_Next((l), (pix))
#define TResourceChainList_Prev(l, pix)			TOpaqueList_Prev((l), (pix))
#define TResourceChainList_GetItem(l, pix)		TOpaqueList_GetItem((l), (pix))
#define TResourceChainList_SetItem(l, pix, wt)	TOpaqueList_SetItem((l), (pix), (wt))
#define TResourceChainList_Remove(l, pix)		TOpaqueList_Remove((l), (pix))
#define TResourceChainList_Append(l, wt)		TOpaqueList_Append((l), (wt))
#define TResourceChainList_Prepend(l, wt)		TOpaqueList_Prepend((l), (wt))

/* functions */
slim_handle
waveResourceInitialize(slim_int in_length, const slim_byte *in_image)
{
	slim_handle ret;
	slim_int network_byte_order;
	TResource *pResource;
	int magic = -2;
	SLIM_ASSERT(in_image != slim_nil);
	SLIM_ENTER(waveResourceInitialize);

	network_byte_order = 0;
	if (*(unsigned char *)&magic == 0xff)
		network_byte_order = 1;

	/* Allocate Resouce Handle */
	ret = slim_handle_alloc(sizeof(*pResource));
	if (ret) {
		pResource = slim_handle_lock(ret);
		if (pResource == slim_nil) {
			slim_handle_free(ret);
			ret = slim_nil;
		} else {
			pResource->fFlag = network_byte_order ? 0 : 1;
			TResourceBag_Initialize(&pResource->fResources, sizeof(TResourceType));
			slim_handle_unlock(ret);
		}
	}

	/* Add resource objects */
	{
		slim_int rest, type, id, lang, length, ok;
		const slim_byte *p;

		rest = in_length;
		p = in_image;
		ok = slim_true;
		while (rest > 0) {
			if (rest < sizeof(TResourceObject)) {
				SLIM_DP(("Loading resource terminated due to the unexpected format error."));
				ok = slim_false;
				break;
			}
			type = get32(p); p += 4;
			id = get32(p); p += 4;
			lang = get32(p); p += 4;
			length = get32(p); p += 4;
			if (rest < length) {
				SLIM_DP(("Loading resource terminated due to the unexpected format error."));
				ok = slim_false;
				break;
			}

			ok = waveResourceAddObject(ret, type, id, lang, (slim_opaque)p, length);
			if (!ok) {
				SLIM_DP(("Loading resource terminated due to the unexpected format error."));
				break;
			}
			length = SLIM_ROUNDUP_P2(length, 4);
			p += length;
			rest -= 16 + length;
		}

		if (!ok) {
			waveResourceFinalize(ret);
			ret = slim_nil;
		}
	}

	return ret;
}

void
waveResourceFinalize(slim_handle in_handle)
{
	TResource *pResource;
	TResourceType Type;
	slim_int i, max;

	SLIM_ASSERT(in_handle != slim_nil);
	SLIM_ENTER(waveResourceFinalize);

	pResource = (TResource *)slim_handle_lock(in_handle);
	max = TResourceBag_Length(&pResource->fResources);
	for (i = 0; i < max; i++) {
		TResourceBag_GetItem(&pResource->fResources, TResourceBag_Last(&pResource->fResources), &Type);
		TResourceBag_RemoveLast(&pResource->fResources);
		TResourceBag_Finalize(&Type.fObjects);
	}
	TResourceBag_Finalize(&pResource->fResources);
	slim_handle_unlock(in_handle);
	slim_handle_free(in_handle);

	return;
}

static slim_bool
waveResourceFindObject(slim_handle in_handle, slim_int in_type, slim_int in_lang, slim_int in_id, slim_opaque *out_obj, slim_opaque *out_altobj, slim_int *out_length, slim_int *out_byteorder)
{
	slim_int r, l, i, len;
	slim_bool bFound;
	TResource *pResource;
	TResourceType *cType, Type;
	TResourceObject *cObj;
	TResourceBagVisit visit;

	SLIM_ENTER(waveResourceFindObject);
	pResource = (TResource *)slim_handle_lock(in_handle);

	/* At first,  search the type */
	len = TResourceBag_Length(&pResource->fResources);
	if (len == 0) {
		slim_handle_unlock(in_handle);
		return slim_false;
	}
	r = len; l = -1; i = (r - l) / 2 + l;
	bFound = slim_false;
	TResourceBag_BeginVisit(&pResource->fResources, TResourceBag_First(&pResource->fResources), &visit);
	while (l + 1 < r) {
		cType = TResourceBag_VisitAt(&pResource->fResources, TResourceBag_Nth(&pResource->fResources, i), &visit);
		if (cType->fType == in_type) {
			bFound = slim_true;
			break;
		}
		if (cType->fType > in_type)
			r = i;
		else /* if (cType->fType < in_type) */
			l = i;
		i = (r - l) / 2 + l;
	}
	TResourceBag_EndVisit(&pResource->fResources, &visit);
	if (bFound == slim_false) {
		slim_handle_unlock(in_handle);
		return slim_false;
	}
	TResourceBag_GetItem(&pResource->fResources, TResourceBag_Nth(&pResource->fResources, i), &Type);

	/* next,  find object by ID */
	len = TResourceBag_Length(&Type.fObjects);
	if (len == 0) {
		slim_handle_unlock(in_handle);
		return slim_false;
	}
	r = len; l = -1; i = (r - l) / 2 + l;
	bFound = slim_false;
	TResourceBag_BeginVisit(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
	while (l + 1 < r) {
		cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
		if (cObj->fID == in_id) {
			bFound = slim_true;
			while (i > 0) {
				/* search first object that have same ID */
				i--;
				cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
				if (cObj->fID != in_id) {
					i++;
					break;
				}
			}
			break;
		}
		if (cObj->fID > in_id)
			r = i;
		else
			l = i;
		i = (r - l) / 2 + l;
	}
	if (!bFound) {
		TResourceBag_EndVisit(&Type.fObjects, &visit);
		slim_handle_unlock(in_handle);
		return slim_false;
	}

	/* Check Language */
	cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
	bFound = slim_false;
	while (cObj && cObj->fID == in_id) {
		if (cObj->fLanguage == in_lang) {
			/* Found the object we really need */
			*out_obj = (slim_opaque)cObj->fPointer;
			if (out_length)
				*out_length = cObj->fLength;
			if (out_byteorder)
				*out_byteorder = pResource->fFlag;
			bFound = slim_true;
			break;
		} else if (cObj->fLanguage == WAVE_RESOURCE_LANGSET_ANON && *out_altobj == slim_nil) {
			/* anonymous one found,  save it to altobj */
			*out_altobj = (slim_opaque)cObj->fPointer;
			if (out_length)
				*out_length = cObj->fLength;
			if (out_byteorder)
				*out_byteorder = pResource->fFlag;
			/* not break */
		}

		cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, ++i), &visit);
	}

	TResourceBag_EndVisit(&Type.fObjects, &visit);
	slim_handle_unlock(in_handle);
	return bFound;
}

static slim_bool
waveResourceAddObject(slim_handle in_handle, slim_int in_type, slim_int in_id, slim_int in_lang, slim_opaque in_obj, slim_int in_length)
{
	slim_int len;
	TResource *pResource;
	TResourceType type;
	TResourceObject obj;

	SLIM_ENTER(waveResourceAddObject);
	pResource = (TResource *)slim_handle_lock(in_handle);

	len = TResourceBag_Length(&pResource->fResources);
	type.fType = in_type - 1;
	if (len) {
		TResourceBag_GetItem(&pResource->fResources, len - 1, &type);
		if (type.fType > in_type) {
			SLIM_DP(("Adding resource unexpected order!!  Ignore this resource."));
			slim_handle_unlock(in_handle);
			return slim_false;
		}
	}
	if (type.fType < in_type) {
		type.fType = in_type;
		TResourceBag_Initialize(&type.fObjects, sizeof (TResourceObject));
		TResourceBag_Append(&pResource->fResources, &type);
	}

	len = TResourceBag_Length(&type.fObjects);
	obj.fID = in_id - 1;
	if (len) {
		TResourceBag_GetItem(&type.fObjects, len - 1, &obj);
		if (obj.fID > in_id) {
			SLIM_DP(("Adding resource unexpected order!!  Ignore this resource."));
			slim_handle_unlock(in_handle);
			return slim_false;
		}
	}
	obj.fID = in_id;
	obj.fLanguage = in_lang;
	obj.fLength = in_length;
	obj.fPointer = (slim_byte *)in_obj;
	TResourceBag_Append(&type.fObjects, &obj);

	len = TResourceBag_Length(&pResource->fResources);
	TResourceBag_SetItem(&pResource->fResources, len - 1, &type);

	slim_handle_unlock(in_handle);
	return slim_true;
}

TResourceChain *
waveResourceSystemChain(void)
{
	return &SLIM_RESOLVE_GLOBAL_VAR(gSystemResourceChain);
}

void
TResourceChain_Initialize(TResourceChain *in_chain)
{
	SLIM_ENTER(TResourceChain_Initialize);
	SLIM_ASSERT(in_chain != slim_nil);

	slim_memset(in_chain, 0, sizeof (*in_chain));
	TResourceChainList_Initialize(&in_chain->fChain);

	return;
}

void
TResourceChain_Finalize(TResourceChain *in_chain)
{
	SLIM_ENTER(TResourceChain_Finalize);
	SLIM_ASSERT(in_chain != slim_nil);
	TResourceChainList_Finalize(&in_chain->fChain);

	return;
}

void
TResourceChain_SetPixelMapInfo(TResourceChain *in_chain, TWWWPixelMapClassPool *in_class, slim_int in_pixelmap_type, slim_int in_pixelmap_type_a)
{
	SLIM_ENTER(TResourceChain_SetPixelMapClass);

	SLIM_ASSERT(in_chain != slim_nil);
	SLIM_ASSERT(in_class != slim_nil);

	in_chain->fWWWPixelMapClassPool = in_class;
	in_chain->fPixelMapType = in_pixelmap_type;
	in_chain->fPixelMapTypeA = in_pixelmap_type_a;
}

void
TResourceChain_Link(TResourceChain *in_chain, slim_handle in_handle)
{
	SLIM_ENTER(TResourceChain_Link);
	SLIM_ASSERT(in_chain != slim_nil);
	SLIM_ASSERT(in_handle != slim_nil);
	if (in_chain == slim_nil || in_handle == slim_nil)
		return;
	TResourceChainList_Prepend(&in_chain->fChain, (slim_opaque)in_handle);
}

void
TResourceChain_Unlink(TResourceChain *in_chain, slim_handle in_handle)
{
	slim_pix pix;
	SLIM_ASSERT(in_chain != slim_nil);
	SLIM_ASSERT(in_handle != slim_nil);
	SLIM_ENTER(TResourceChain_Unlink);

	if (in_chain == slim_nil || in_handle == slim_nil)
		return;
	pix = TResourceChainList_First(&in_chain->fChain);
	while (pix != slim_pix_nil) {
		if (TResourceChainList_GetItem(&in_chain->fChain, pix) == (slim_opaque)in_handle) {
			TResourceChainList_Remove(&in_chain->fChain, pix);
			break;
		}
		pix = TResourceChainList_Next(&in_chain->fChain, pix);
	}
}

void
TResourceChain_SelectLanguage(TResourceChain *in_chain, slim_int in_language)
{
	SLIM_ENTER(TResourceChain_SelectLanguage);
	SLIM_ASSERT(in_chain != slim_nil);

	in_chain->fLanguage = in_language;
}

slim_opaque
TResourceChain_ItemReference(TResourceChain *in_chain, slim_int in_type, slim_int in_id, slim_int *out_length, slim_int *out_byteorder)
{
	slim_pix cur;
	slim_opaque obj, altobj;

	SLIM_ENTER(TResourceChain_ItemReference);
	obj = altobj = slim_nil;
	cur = TResourceChainList_First(&in_chain->fChain);
	while (cur != slim_pix_nil) {
		slim_handle rsc;

		rsc = (slim_handle)TResourceChainList_GetItem(&in_chain->fChain, cur);

		if (waveResourceFindObject(rsc, in_type, in_chain->fLanguage, in_id, &obj, &altobj, out_length, out_byteorder)) {
			break;
		}
		cur = TResourceChainList_Next(&in_chain->fChain, cur);
	}
	if (obj == slim_nil)
		obj = altobj;
	return obj;
}

static slim_int
waveResourceEnumObject(slim_handle in_handle, slim_int in_type, slim_int in_lang, slim_int in_id)
{
	slim_int r, l, i, len;
	slim_bool bFound;
	TResource *pResource;
	TResourceType *cType, Type;
	TResourceObject *cObj;
	TResourceBagVisit visit;

	SLIM_ENTER(waveResourceEnumObject);
	pResource = (TResource *)slim_handle_lock(in_handle);

	/* At first,  search the type */
	len = TResourceBag_Length(&pResource->fResources);
	if (len == 0) {
		slim_handle_unlock(in_handle);
		return -1;
	}
	r = len; l = -1; i = (r - l) / 2 + l;
	bFound = slim_false;
	TResourceBag_BeginVisit(&pResource->fResources, TResourceBag_First(&pResource->fResources), &visit);
	while (l + 1 < r) {
		cType = TResourceBag_VisitAt(&pResource->fResources, TResourceBag_Nth(&pResource->fResources, i), &visit);
		if (cType->fType == in_type) {
			bFound = slim_true;
			break;
		}
		if (cType->fType > in_type)
			r = i;
		else /* if (cType->fType < in_type) */
			l = i;
		i = (r - l) / 2 + l;
	}
	TResourceBag_EndVisit(&pResource->fResources, &visit);
	if (bFound == slim_false) {
		slim_handle_unlock(in_handle);
		return -1;
	}
	TResourceBag_GetItem(&pResource->fResources, TResourceBag_Nth(&pResource->fResources, i), &Type);

	/* next,  find object by ID */
	len = TResourceBag_Length(&Type.fObjects);
	if (len == 0) {
		slim_handle_unlock(in_handle);
		return -1;
	}
	r = len; l = -1; i = (r - l) / 2 + l;
	bFound = slim_false;
	TResourceBag_BeginVisit(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
	while (l + 1 < r) {
		cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
		if (cObj->fID == in_id) {
			bFound = slim_true;
			while (i > 0) {
				/* search first object that have same ID */
				i--;
				cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
				if (cObj->fID != in_id) {
					i++;
					break;
				}
			}
			break;
		}
		if (cObj->fID > in_id)
			r = i;
		else
			l = i;
		i = (r - l) / 2 + l;
	}
	if (i == -1)
		i = 0;
	for (/* nop */; i < len; i++) {
		cObj = TResourceBag_VisitAt(&Type.fObjects, TResourceBag_Nth(&Type.fObjects, i), &visit);
		if (cObj->fID > in_id
			&& (cObj->fLanguage == in_lang
			    || cObj->fLanguage == WAVE_RESOURCE_LANGSET_ANON)) {
			/* found */
			break;
		}
	}
	if (i == len)
		i = -1;
	else
		i = cObj->fID;

	TResourceBag_EndVisit(&Type.fObjects, &visit);
	slim_handle_unlock(in_handle);
	return i;
}

slim_int
TResourceChain_EnumItems(TResourceChain *in_chain, slim_int in_type, slim_int in_id)
{
	slim_pix cur;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_opaque obj, altobj;
#endif
	slim_int id;

	SLIM_ENTER(TResourceChain_EnumItems);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	obj = altobj = slim_nil;
#endif
	cur = TResourceChainList_First(&in_chain->fChain);
	id = -1;
	while (cur != slim_pix_nil) {
		slim_int cid;
		slim_handle rsc;

		rsc = (slim_handle)TResourceChainList_GetItem(&in_chain->fChain, cur);
		cid = waveResourceEnumObject(rsc, in_type, in_chain->fLanguage, in_id);
		if (cid > in_id && (id == -1 || cid < id)) {
			id = cid;
			if (id == in_id + 1) {
				/* It's enough. */
				break;
			}
		}

		cur = TResourceChainList_Next(&in_chain->fChain, cur);
	}
	return id;
}


slim_opaque
GetRscObject(slim_int in_type, slim_int in_id, slim_int *out_len, slim_int *out_byteorder)
{
	slim_opaque ret;

	SLIM_ENTER(GetRscObject);
	ret = TResourceChain_ItemReference(waveResourceSystemChain(), in_type, in_id, out_len, out_byteorder);
	if (ret == 0) {
		SLIM_DP(("GetRscObject() failed for Type: %d ID: %d LANG: %d", in_type, in_id, waveResourceSystemChain()->fLanguage));
		return slim_nil;
	}
	return ret;
}

static slim_opaque
CopyObject(slim_int in_type, slim_int in_id, slim_int *out_len, slim_int *out_byteorder)
{
	slim_opaque ret, copy;
	slim_int sz;

	SLIM_ENTER(CopyObject);
	ret = TResourceChain_ItemReference(waveResourceSystemChain(), in_type, in_id, &sz, out_byteorder);
	if (ret == 0) {
		SLIM_DP(("CopyObject() failed for Type: %d ID: %d LANG: %d", in_type, in_id, waveResourceSystemChain()->fLanguage));
		return slim_nil;
	}
	if (out_len)
		*out_len = sz;
	copy = slim_memory_alloc(sz);
	if (copy) {
		slim_memcpy (copy, ret, sz);
	}
	return copy;
}

static void
DeleteObject(slim_opaque in_object)
{
	SLIM_ENTER(DisposeObject);
	slim_memory_free(in_object);
}

slim_char *
GetText(slim_int in_id)
{
	slim_byte *ret;

	SLIM_ENTER(GetText);
	ret = (slim_byte *)GetRscObject(WAVE_RESOURCE_TYPE_STRING, in_id, slim_nil, slim_nil);
	if (ret == 0) {
		SLIM_DP(("GetText() failed for ID: %d LANG: %d", in_id, waveResourceSystemChain()->fLanguage));
		return SLIM_T("");
	}
	return (slim_char *)ret;
}

TDialogTemplate *
GetDialogTemplate(slim_int in_id)
{
	TDialogTemplate *ret;
	slim_int byteorder, i, len;

	SLIM_ENTER(GetDialogTemplate);
	ret = (TDialogTemplate *)CopyObject(WAVE_RESOURCE_TYPE_DIALOG, in_id, &len, &byteorder);
	if (ret == slim_nil) {
		SLIM_DP(("GetDialog() failed for ID: %d LANG: %d", in_id, waveResourceSystemChain()->fLanguage));
		return slim_nil;
	}
	if (byteorder) {
		ret->fNumItems = (slim_int)swap32((slim_word)ret->fNumItems);
		ret->fTitle = (slim_char *)swap32((slim_word)ret->fTitle);
		ret->fRect.fX = (slim_int)swap32((slim_word)ret->fRect.fX);
		ret->fRect.fY = (slim_int)swap32((slim_word)ret->fRect.fY);
		ret->fRect.fWidth = (slim_int)swap32((slim_word)ret->fRect.fWidth);
		ret->fRect.fHeight = (slim_int)swap32((slim_word)ret->fRect.fHeight);
		ret->fItems = (TDialogTemplateItem *)swap32((slim_word)ret->fItems);
		ret->fItemLayoutInfo = (TDialogTemplateItemLayout *)swap32((slim_word)ret->fItemLayoutInfo);
		ret->fSkinID = (slim_int)swap32((slim_word)ret->fSkinID);
	}
	ret->fItems = (TDialogTemplateItem *)CopyObject(WAVE_RESOURCE_TYPE_DIALOGITEM, (slim_int)ret->fItems, &len, &byteorder);
	if (ret->fItems == slim_nil){
		DeleteObject((slim_opaque)ret);
		return slim_nil;
	}

	ret->fTitle = (slim_char *)GetRscObject(WAVE_RESOURCE_TYPE_STRING, (slim_int)ret->fTitle, &len, slim_nil);
	for (i = 0; i < ret->fNumItems; i++) {
		TDialogTemplateItem *pItem = &ret->fItems[i];
		slim_int rest;
		slim_word *p;

		if (byteorder) {
			p = (slim_word *)pItem;
			for (rest = sizeof(TDialogTemplateItem) / sizeof(slim_word); rest > 0; rest--) {
				*p = swap32(*p);
				p++;
			}
		}

		if (pItem->fTitle)
			pItem->fTitle = GetText((slim_int)pItem->fTitle);
		if (pItem->fType == WAVE_COMPO_TYPE_BITMAP)
				pItem->fParam = (slim_opaque)GetPixelMapHandle((slim_int)pItem->fParam);
	}
	ret->fItemLayoutInfo = 0;
	return ret;
}

void
DeleteDialogTemplate(TDialogTemplate *in_tmpl)
{
	slim_int i;
	TDialogTemplateItem *pItem;
	SLIM_ENTER(DeleteDialogTemplate);

	pItem = in_tmpl->fItems;
	for (i = 0; i < in_tmpl->fNumItems; i++) {
		if (pItem->fType == WAVE_COMPO_TYPE_BITMAP) {
			if (pItem->fParam)
				DeletePixelMapHandle((slim_handle)pItem->fParam);
		}
		pItem++;
	}
	if (in_tmpl->fNumItems > 0 && in_tmpl->fItems != slim_nil)
		DeleteObject((slim_opaque)in_tmpl->fItems);
	DeleteObject((slim_opaque)in_tmpl);
}

TMenuTemplate *
GetMenuTemplate(slim_int in_id)
{
	TMenuTemplate *templ;
	TMenuItem *pItem;
	slim_int byteorder, sz, i, items;

	SLIM_ENTER(GetMenuTemplate);
	templ = (TMenuTemplate *)CopyObject(WAVE_RESOURCE_TYPE_MENU, in_id, &sz, &byteorder);
	if (templ == 0 || sz != sizeof(TMenuTemplate)) {
		SLIM_DP(("GetMenu() failed for ID: %d LANG: %d", in_id, waveResourceSystemChain()->fLanguage));
		return slim_nil;
	}

	if (byteorder) {
		templ->fFlag = (slim_int)swap32((slim_word)templ->fFlag);
		templ->fNumItems = (slim_int)swap32((slim_word)templ->fNumItems);
		templ->fCaption = (slim_char *)swap32((slim_word)templ->fCaption);
		templ->fParentID = (TMenuTemplate *)swap32((slim_word)templ->fParentID);
		templ->fSkinID = (slim_int)swap32((slim_word)templ->fSkinID);
		for (i = 0; i < MENU_STYLE_DATA_CNT; i++)
			templ->fStyle[i] = (slim_int)swap32((slim_word)templ->fStyle[i]);
		templ->fItems = (TMenuItem *)(swap32((slim_int)templ->fItems));
	}

	items = (slim_int)templ->fItems;
	templ->fItems = slim_nil;
	pItem = (TMenuItem *)CopyObject(WAVE_RESOURCE_TYPE_MENUITEM, items, &sz, &byteorder);
	if (pItem == 0 || sz < sizeof(TMenuItem) * templ->fNumItems) {
		SLIM_DP(("GetMenu() failed for ID: %d LANG: %d", items, waveResourceSystemChain()->fLanguage));
		DeleteObject((slim_opaque)templ);
		return slim_nil;
	}
	templ->fItems = pItem;

	for (i = 0; i < templ->fNumItems; i++) {
		if (byteorder) {
			pItem->fID = (slim_int)swap32((slim_word)pItem->fID);
			pItem->fDisabled = (slim_int)swap32((slim_word)pItem->fDisabled);
			pItem->fCaption = (slim_char *)swap32((slim_word)pItem->fCaption);
			pItem->fSubMenu = (TMenuTemplate *)swap32((slim_word)pItem->fSubMenu);
		}
		if (pItem->fID < 0)
			break;
		if (pItem->fCaption)
			pItem->fCaption = GetText((slim_int)pItem->fCaption);
		if (pItem->fSubMenu)
			pItem->fSubMenu = GetMenuTemplate((slim_int)pItem->fSubMenu);
		pItem++;
	}
	return templ;
}

void
DeleteMenuTemplate(TMenuTemplate *in_tmpl)
{
	TMenuTemplate *templ;
	TMenuItem *pItem;
	slim_int i;
	SLIM_ENTER(DeleteMenuTemplate);

	templ = in_tmpl;
	pItem = templ->fItems;
	for (i = 0; i < templ->fNumItems; i++) {
		if (pItem[i].fSubMenu)
			DeleteMenuTemplate(pItem[i].fSubMenu);
	}
	if (templ->fNumItems > 0 && templ->fItems != slim_nil)
		DeleteObject((slim_opaque)pItem);
	DeleteObject((slim_opaque)in_tmpl);
}

TAccelerator *
GetAccelerators(slim_int in_id)
{
	TAccelerator *ret, *pItem;
	slim_int byteorder, sz, rest;

	SLIM_ENTER(GetAccelerator);
	ret = (TAccelerator *)CopyObject(WAVE_RESOURCE_TYPE_ACCELERATORS, in_id, &sz, &byteorder);
	if (ret == 0) {
		SLIM_DP(("GetAccelerator() failed for ID: %d LANG: %d", in_id, waveResourceSystemChain()->fLanguage));
		return slim_nil;
	}

	rest = sz;
	pItem = ret;
	while (rest > 0) {
		if (byteorder) {
			pItem->fKeyCode = (slim_int)swap32((slim_word)pItem->fKeyCode);
			pItem->fModifiers = (slim_int)swap32((slim_word)pItem->fModifiers);
			pItem->fActionID = (slim_int)swap32((slim_word)pItem->fActionID);
		}
		if (pItem->fKeyCode < 0)
			break;
		pItem++;
		rest -= sizeof(TAccelerator);
	}
	return ret;
}

void
DeleteAccelerators(TAccelerator *in_tmpl)
{
	SLIM_ENTER(DeleteAccelerator);

	DeleteObject((slim_opaque)in_tmpl);
}

slim_bool
GetPixelMap(slim_int in_id, TWWWPixelMap *out_dest)
{
	TPixelMapResource *pResource;
	slim_int sz, byteorder;

	SLIM_ENTER(GetPixelMap);

	pResource = (TPixelMapResource *)TResourceChain_ItemReference(waveResourceSystemChain(), WAVE_RESOURCE_TYPE_BITMAP, in_id, &sz, &byteorder);
	return (GetPixelMapSub(pResource, out_dest) == slim_nil ? slim_false : slim_true);
}

slim_handle
GetPixelMapHandle(slim_int in_id)
{
	TPixelMapResource *pResource;
	slim_int sz, byteorder;

	SLIM_ENTER(GetPixelMapHandle);

	pResource = (TPixelMapResource *)TResourceChain_ItemReference(waveResourceSystemChain(), WAVE_RESOURCE_TYPE_BITMAP, in_id, &sz, &byteorder);
	if (sz == 0 || pResource == slim_nil)
		return slim_nil;
	return (slim_handle)GetPixelMapSub(pResource, slim_nil);
}

void
DeletePixelMapHandle(slim_handle in_handle)
{
	SLIM_ENTER(DeletePixelMapHandle);
	TWWWPixelMap_Finalize(slim_handle_lock(in_handle));
	slim_handle_unlock(in_handle);
	slim_handle_free(in_handle);
}

slim_opaque
GetStyle(slim_int in_id, slim_int *out_sz)
{
	slim_int sz, byteorder;
	slim_byte *ret, *rsc;

	SLIM_ENTER(GetStyle);

	SLIM_ASSERT(out_sz != slim_nil);
	if (out_sz == slim_nil)
		return slim_nil;
	rsc = (slim_byte *)TResourceChain_ItemReference(waveResourceSystemChain(), WAVE_RESOURCE_TYPE_STYLE, in_id, &sz, &byteorder);
	if (rsc == slim_nil)
		return slim_nil;
	SLIM_ASSERT((sz % sizeof(slim_word)) == 0);
	ret = slim_memory_alloc(sz);
	if (ret) {
		if (byteorder) {
			slim_int i;
			slim_word *p, *q;

			p = (slim_word *)ret;
			q = (slim_word *)rsc;
			for (i = 0; i < sz / sizeof(slim_word); i++) {
				slim_word tmp = *q++;
				*p++ = swap32(tmp);
			}
		} else
			slim_memcpy(ret, rsc, sz);
	}
	*out_sz = sz;
	return (slim_opaque)ret;
}

void
DeleteStyle(slim_opaque in_style)
{
	SLIM_ENTER(DeleteStyle);

	SLIM_ASSERT(in_style != slim_nil);
	if (in_style != slim_nil)
		slim_memory_free(in_style);
}

slim_opaque
GetSkin(slim_int in_id, slim_int *out_sz)
{
	slim_int sz, byteorder;
	slim_byte *ret, *rsc;

	SLIM_ENTER(GetSkin);

	SLIM_ASSERT(out_sz != slim_nil);
	if (out_sz == slim_nil)
		return slim_nil;
	rsc = (slim_byte *)TResourceChain_ItemReference(waveResourceSystemChain(), WAVE_RESOURCE_TYPE_SKIN, in_id, &sz, &byteorder);
	if (rsc == slim_nil)
		return slim_nil;
	SLIM_ASSERT((sz % sizeof(slim_word)) == 0);
	ret = slim_memory_alloc(sz);
	if (ret) {
		if (byteorder) {
			slim_int i;
			slim_word *p, *q;

			p = (slim_word *)ret;
			q = (slim_word *)rsc;
			for (i = 0; i < sz / sizeof(slim_word); i++) {
				slim_word tmp = *q++;
				*p++ = swap32(tmp);
			}
		} else
			slim_memcpy(ret, rsc, sz);
	}
	*out_sz = sz;
	return (slim_opaque)ret;
}

void
DeleteSkin(slim_opaque in_skin)
{
	SLIM_ENTER(DeleteSkin);

	SLIM_ASSERT(in_skin != slim_nil);
	if (in_skin != slim_nil)
		slim_memory_free(in_skin);
}

slim_opaque
GetAppStyle(slim_int in_id, slim_int *out_sz)
{
	slim_int sz, byteorder;
	slim_byte *ret, *rsc;

	SLIM_ENTER(GetAppStyle);

	SLIM_ASSERT(out_sz != slim_nil);
	if (out_sz == slim_nil)
		return slim_nil;
	rsc = (slim_byte *)TResourceChain_ItemReference(waveResourceSystemChain(), WAVE_RESOURCE_TYPE_APPSTYLE, in_id, &sz, &byteorder);
	if (rsc == slim_nil)
		return slim_nil;
	SLIM_ASSERT((sz % sizeof(slim_word)) == 0);
	ret = slim_memory_alloc(sz);
	if (ret) {
		if (byteorder) {
			slim_int i;
			slim_word *p, *q;

			p = (slim_word *)ret;
			q = (slim_word *)rsc;
			for (i = 0; i < sz / sizeof(slim_word); i++) {
				slim_word tmp = *q++;
				*p++ = swap32(tmp);
			}
		} else
			slim_memcpy(ret, rsc, sz);
	}
	*out_sz = sz;
	return (slim_opaque)ret;
}

void
DeleteAppStyle(slim_opaque in_appstyle)
{
	SLIM_ENTER(DeleteAppStyle);

	SLIM_ASSERT(in_appstyle != slim_nil);
	if (in_appstyle != slim_nil)
		slim_memory_free(in_appstyle);
}

TWWWPixelMap *
GetPixelMapSub(TPixelMapResource *in_resource, TWWWPixelMap *out_dest)
{
	slim_int type, w, h, align, n, offset, tmp, flag, byteorder, pixmaptype;
	TWWWPixelMap *result;
	slim_handle hdl;
	void *palette, *mask;
	TResourceChain *chain;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	pixmaptype = SLIM_WWWPIXMAP_TYPE_UNKNOWN;
#endif

	SLIM_ENTER(GetPixelMapSub);

	SLIM_ASSERT(in_resource != slim_nil);
	if (in_resource == slim_nil)
		return slim_nil;

	chain = waveResourceSystemChain();
	if (chain->fWWWPixelMapClassPool == slim_nil){
		TScreen *screen;
		TWave *wave;
		TWnd desktop;

		wave = chain->fWave;
		desktop = TWave_ActiveDesktopWnd(wave);
		screen = TWnd_Screen(desktop);
		chain->fWWWPixelMapClassPool = &wave->fWWWPixelMapClassPool;
		chain->fPixelMapType = screen->fPixelMapType;
		chain->fPixelMapTypeA = screen->fPixelMapTypeA;
	}
	byteorder = slim_true;
	if (in_resource->fByteOrder == WAVE_PIXELMAP_RESOURCE_HOST_BYTEORDER)
		byteorder = slim_false;

	type = in_resource->fType;
	w = in_resource->fWidth;
	h = in_resource->fHeight;
	align = in_resource->fAlignment;
	n = in_resource->fPaletteEntry;
	flag = in_resource->fFlag;
	if (byteorder) {
		type = swap32(type);
		w = swap32(w);
		h = swap32(h);
		align = swap32(align);
		n = swap32(n);
		flag = swap32(flag);
	}

	if (out_dest == slim_nil) {
		hdl = slim_handle_alloc(sizeof(TWWWPixelMap));
		if (hdl == slim_nil)
			return slim_nil;
		result = (TWWWPixelMap *)slim_handle_lock(hdl);
	} else {
		result = out_dest;
	}
	
	palette = mask = slim_nil;
	TWWWPixelMap_Initialize(result, chain->fWWWPixelMapClassPool);
	TWWWPixelMap_SetPaletteType(result, chain->fPixelMapTypeA);
	switch (type) {
	case WAVE_PIXELMAP_RESOURCE_INDEX1:
		tmp = SLIM_ROUNDUP_P2(w,  8);
		tmp /= 8;
		offset = SLIM_ROUNDUP_P2(tmp, align);
		offset *= h;
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			tmp *= h;
			offset += SLIM_ROUNDUP_P2(tmp, align);
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX1;
		break;
	case WAVE_PIXELMAP_RESOURCE_INDEX2:
		tmp = SLIM_ROUNDUP_P2(w, 4);
		tmp /= 4;
		offset = SLIM_ROUNDUP_P2(tmp, align);
		offset *= h;
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			tmp *= h;
			offset += SLIM_ROUNDUP_P2(tmp, align);
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX2;
		break;
	case WAVE_PIXELMAP_RESOURCE_INDEX4:
		tmp = SLIM_ROUNDUP_P2(w, 2);
		tmp /= 2;
		offset = SLIM_ROUNDUP_P2(tmp, align);
		offset *= h;
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			tmp *= h;
			offset += SLIM_ROUNDUP_P2(tmp, align);
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX4;
		break;
	case WAVE_PIXELMAP_RESOURCE_INDEX8:
		offset = SLIM_ROUNDUP_P2(w, align);
		offset *= h;
		offset = SLIM_ROUNDUP_P2(offset, align);
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			offset *= 2;
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX8;
		break;
	case WAVE_PIXELMAP_RESOURCE_ARGB12:
		pixmaptype = SLIM_WWWPIXMAP_ARGB12;
		break;
	case WAVE_PIXELMAP_RESOURCE_RGB16:
		offset = SLIM_ROUNDUP_P2(w * 2, align);
		offset *= h;
		pixmaptype = SLIM_WWWPIXMAP_RGB16;
		break;
	case WAVE_PIXELMAP_RESOURCE_RGB16MASK:
		offset = SLIM_ROUNDUP_P2(w * 2, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_RGB16MASK;
		break;
	case WAVE_PIXELMAP_RESOURCE_ARGB16:
		pixmaptype = SLIM_WWWPIXMAP_ARGB16;
		break;
	case WAVE_PIXELMAP_RESOURCE_RGAB16:
		pixmaptype = SLIM_WWWPIXMAP_RGAB16;
		break;
	case WAVE_PIXELMAP_RESOURCE_ARGB32:
		pixmaptype = SLIM_WWWPIXMAP_ARGB32;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL32:
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL32;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL32MASK:
		offset = SLIM_ROUNDUP_P2(w * 4, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL32MASK;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL16:
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL16;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL16MASK:
		offset = SLIM_ROUNDUP_P2(w * 2, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL16MASK;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL8:
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL8;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL8MASK:
		offset = SLIM_ROUNDUP_P2(w, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL8MASK;
		break;
	}
	TWWWPixelMap_SetType(result, pixmaptype);
	TWWWPixelMap_SetSize(result, w, h);
	TWWWPixelMap_SetStaticPixels(result, in_resource->fPixels, mask, palette);
	if (pixmaptype != chain->fPixelMapType && pixmaptype != chain->fPixelMapTypeA) {
		if ((flag & WAVE_PIXELMAP_RESOURCE_FLAG_TRANSPARENT) == 0) {
			TWWWPixelMap_Optimize(result, chain->fPixelMapType);
		} else {
			TWWWPixelMap_Optimize(result, chain->fPixelMapTypeA);
		}
	}
	if ((flag & WAVE_PIXELMAP_RESOURCE_FLAG_TRANSPARENT) == 0) {
		result->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE; 
	}
	if (out_dest)
		return result;
	else {
		slim_handle_unlock(hdl);
		return (TWWWPixelMap *)hdl;
	}
}
