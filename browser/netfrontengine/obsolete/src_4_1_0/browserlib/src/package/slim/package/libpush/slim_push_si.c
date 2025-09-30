/*
	slim_push_si.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>



/* made by keyboard-macro */

#define TSIItemTree_TreeInitialize(self) (TTree_Initialize(&(self)->fBase))
#define TSIItemTree_TreeFinalize(self) (TTree_Finalize(&(self)->fBase))
#define TSIItemTree_MakeEmpty(self) (TTree_MakeEmpty(&(self)->fBase))
#define TSIItemTree_Root(self) (TTree_Root(&(self)->fBase))
#define TSIItemTree_SetRoot(self,pix) (TTree_SetRoot(&(self)->fBase,(pix)))
#define TSIItemTree_ParentItem(self,pix) (TTree_Parent(&(self)->fBase,(pix)))
#define TSIItemTree_FirstChild(self,pix) (TTree_FirstChild(&(self)->fBase,(pix)))
#define TSIItemTree_LastChild(self,pix) (TTree_LastChild(&(self)->fBase,(pix)))
#define TSIItemTree_NextItem(self,pix) (TTree_Next(&(self)->fBase,(pix)))
#define TSIItemTree_PrevItem(self,pix) (TTree_Prev(&(self)->fBase,(pix)))
#define TSIItemTree_NewItem(self,size) (TTree_ZeroNewItem(&(self)->fBase,(size)))
#define TSIItemTree_ZeroNewItem(self,size) (TTree_ZeroNewItem(&(self)->fBase,(size)))
#define TSIItemTree_RemoveItem(self,pix) {TSIItemTree_DebugRemoveItem(self,pix); TTree_Remove(&(self)->fBase,(pix));}
#define TSIItemTree_LockItem(self,pix) (TTree_LockItem(&(self)->fBase,(pix)))
#define TSIItemTree_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fBase,(pix)))
#define TSIItemTree_LocateItem(self,pix) (TTree_LocateItem(&(self)->fBase,(pix)))
#define TSIItemTree_UnlocateItem(self,pix) (TTree_UnlocateItem(&(self)->fBase,(pix)))
#define TSIItemTree_UnchainItem(self,pix) (TTree_Unchain(&(self)->fBase,(pix)))
#define TSIItemTree_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(&(self)->fBase,(parent),(pix)))
#define TSIItemTree_ChainChildAfter(self,parent,after,pix) (TTree_ChainChildAfter(&(self)->fBase,(parent),(after),(pix)))
#define TSIItemTree_ChainChildBefore(self,parent,before,pix) (TTree_ChainChildBefore(&(self)->fBase,(parent),(before),(pix)))
#define TSIItemTree_Unchain(self,pix) (TTree_Unchain((self),(pix)))
#define TSIItemTree_Foreach1(s, p, c, a, o) (TTree_Foreach1(&((s)->fBase),(p),(c),(a),(o)))
#define TSIItemTree_NodeCmp(self, pix1, dir1, pix2, dir2) (TTree_NodeCmp(&(self)->fBase,(pix1),(dir1),(pix2),(dir2)))

/* ugh! You must modify "tree" to "self" */
#define TSIItemTreeTraverse_Initialize(trav,pix,dir) (TTreeTraverse_Initialize((trav),(pix),(dir)))
#define TSIItemTreeTraverse_Next(trav,tree,pix,dir) (TTreeTraverse_Next((trav),&(tree)->fBase,(pix),(dir)))
#define TSIItemTreeTraverse_Prev(trav,tree,pix,dir) (TTreeTraverse_Prev((trav),&(tree)->fBase,(pix),(dir)))
#define TSIItemTreeTraverse_Visited(trav,pix,dir) (TTreeTraverse_Visited((trav),(pix),(dir)))
#define TSIItemTreeTraverse_SkipDescendants(trav) (TTreeTraverse_SkipDescendants((trav)))


/* generate by keyboard macro */
#define TSIItem_TreeInitialize(self) TSIItemTree_TreeInitialize(&(self)->fTree) 
#define TSIItem_TreeFinalize(self) TSIItemTree_TreeFinalize(&(self)->fTree) 
#define TSIItem_MakeEmpty(self) TSIItemTree_MakeEmpty(&(self)->fTree) 
#define TSIItem_Root(self) TSIItemTree_Root(&(self)->fTree) 
#define TSIItem_SetRoot(self,pix) TSIItemTree_SetRoot(&(self)->fTree,pix) 
#define TSIItem_ParentItem(self,pix) TSIItemTree_ParentItem(&(self)->fTree,pix) 
#define TSIItem_FirstChild(self,pix) TSIItemTree_FirstChild(&(self)->fTree,pix) 
#define TSIItem_LastChild(self,pix) TSIItemTree_LastChild(&(self)->fTree,pix) 
#define TSIItem_NextItem(self,pix) TSIItemTree_NextItem(&(self)->fTree,pix) 
#define TSIItem_PrevItem(self,pix) TSIItemTree_PrevItem(&(self)->fTree,pix) 
#define TSIItem_NewItem(self,size) TSIItemTree_NewItem(&(self)->fTree,size) 
#define TSIItem_ZeroNewItem(self,size) TSIItemTree_ZeroNewItem(&(self)->fTree,size) 
#define TSIItem_RemoveItem(self,pix) TSIItemTree_RemoveItem(&(self)->fTree,pix) 
#define TSIItem_LockItem(self,pix) TSIItemTree_LockItem(&(self)->fTree,pix) 
#define TSIItem_UnlockItem(self,pix) TSIItemTree_UnlockItem(&(self)->fTree,pix) 
#define TSIItem_LocateItem(self,pix) TSIItemTree_LocateItem(&(self)->fTree,pix) 
#define TSIItem_UnlocateItem(self,pix) TSIItemTree_UnlocateItem(&(self)->fTree,pix) 
#define TSIItem_UnchainItem(self,pix) TSIItemTree_UnchainItem(&(self)->fTree,pix) 
#define TSIItem_ChainChildLast(self,parent,pix) TSIItemTree_ChainChildLast(&(self)->fTree,parent,pix) 
#define TSIItem_ChainChildAfter(self,parent,after,pix) TSIItemTree_ChainChildAfter(&(self)->fTree,parent,after,pix) 
#define TSIItem_ChainChildBefore(self,parent,before,pix) TSIItemTree_ChainChildBefore(&(self)->fTree,parent,before,pix) 
#define TSIItem_Unchain(self,pix) TSIItemTree_Unchain(&(self)->fTree,pix) 

#define TSIItemTraverse_Initialize(trav,pix,dir) TSIItemTreeTraverse_Initialize(trav,pix,dir) 
#define TSIItemTraverse_Next(trav,self,pix,dir) TSIItemTreeTraverse_Next(trav,&(self)->fTree,pix,dir) 
#define TSIItemTraverse_Prev(trav,self,pix,dir) TSIItemTreeTraverse_Prev(trav,&(self)->fTree,pix,dir) 
#define TSIItemTraverse_Visited(trav,pix,dir) TSIItemTreeTraverse_Visited(trav,pix,dir) 
#define TSIItemTraverse_SkipDescendants(trav) TSIItemTreeTraverse_SkipDescendants(trav) 



/* for TSIManager */
#define TSIList_Initialize(list)	(TSpecList_Initialize(&(list)->fBase, sizeof(TSIItem)))
#define TSIList_Finalize(list)		{TSpecList_Finalize(&(list)->fBase);}
#define TSIList_MakeEmpty(list)		{TSpecList_MakeEmpty(&(list)->fBase);}
#define TSIList_IsEmpty(list)		(TSpecList_IsEmpty(&(list)->fBase))
#define TSIList_Last(list)		(TSpecList_Last(&(list)->fBase))
#define TSIList_Prev(list, pix)		(TSpecList_Prev(&(list)->fBase,(pix)))
#define TSIList_Nth(list, n)		(TSpecList_Nth(&(list)->fBase, (n)))
#define TSIList_Prepend(list, item)			(TSpecList_Prepend(&(list)->fBase, (item)))
#define TSIList_InsertBefore(list, pix, item)	(TSpecList_InsertBefore(&(list)->fBase, (pix), (item)))
#define TSIList_InsertAfter(list, pix, item)	(TSpecList_InsertAfter(&(list)->fBase, (pix), (item)))
#define TSIList_Append(list, item)			(TSpecList_Append(&(list)->fBase, (item)))
#define TSIList_Remove(list, pix)				(TSpecList_Remove(&(list)->fBase, (pix)))
#define TSIList_VisitAt(list, pix, visit)		((TSIItem *)(TSpecList_VisitAt(&(list)->fBase, (pix), (visit))))
#define TSIList_ChainLast(list, pix)   (TSpecList_ChainLast(&(list)->fBase, (pix)))

#define TSIManager_ListInitialize(self) TSIList_Initialize(&(self)->fItemList)
#define TSIManager_ListFinalize(self) TSIList_Finalize(&(self)->fItemList)
#define TSIManager_MakeEmpty(self) TSIList_MakeEmpty(&(self)->fItemList)
#define TSIManager_IsEmpty(self) TSIList_IsEmpty(&(self)->fItemList)
#define TSIManager_Last(self) TSIList_Last(&(self)->fItemList)
#define TSIManager_Prev(self, pix) TSIList_Prev(&(self)->fItemList, pix)
#define TSIManager_Nth(self, n) TSIList_Nth(&(self)->fItemList, n)
#define TSIManager_Prepend(self, item) TSIList_Prepend(&(self)->fItemList, item)
#define TSIManager_InsertBefore(self, pix, item) TSIList_InsertBefore(&(self)->fItemList, pix, item)
#define TSIManager_InsertAfter(self, pix, item) TSIList_InsertAfter(&(self)->fItemList, pix, item)
#define TSIManager_Append(self, item) TSIList_Append(&(self)->fItemList, item)
#define TSIManager_NewItem(self) TSIList_NewItem(&(self)->fItemList)
#define TSIManager_Remove(self, pix) TSIList_Remove(&(self)->fItemList, pix)
#define TSIManager_VisitAt(self, pix, visit) TSIList_VisitAt(&(self)->fItemList, pix, visit)
#define TSIManager_ChainLast(self, pix) TSIList_ChainLast(&(self)->fItemList, (pix))


#define TSIContentHandler_Class(self) ((TSIContentHandlerClass*)(self)->fBase.fClass)


static slim_pix TSIManager_SIItemNew(TSIManager *self);


/* ugh! */
static slim_pix
TSIList_NewItem(TSIList *self)
{
	TListItemHolder *holder;
	slim_pix pix;

	pix = TBag_AllocHolder(&(self)->fBase.fBase.fBase, (TBagItemHolder **)&holder);
	if(pix == slim_pix_nil)
		return slim_pix_nil;

	holder->fPrev = slim_pix_nil;
	TList_Unlocate(&self->fBase.fBase, pix);
	return pix;
}

/* may be we should use token */
static slim_int
TSIElement_FindSS(slim_char *in_s, slim_int in_len)
{
	if(slim_ss_streq_ss(in_s, in_len, SLIM_T("si"), 2)){
		return SLIM_E_SI_SI;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("indication"), sizeof("indication")-1)){
		return SLIM_E_SI_INDICATION;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("info"), sizeof("info")-1)){
		return SLIM_E_SI_INFO;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("item"), sizeof("item")-1)){
		return SLIM_E_SI_ITEM;
	}else{
		return SLIM_E_SI_UNKNOWN;
	}
}

/* may be we should use token */
static slim_int
TSIElementAttr_FindSS(slim_char *in_s, slim_int in_len)
{
	if(slim_ss_streq_ss(in_s, in_len, SLIM_T("href"), 4)){
		return SLIM_E_SI_ATTR_HREF;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("si-id"), sizeof("si-id")-1)){
		return SLIM_E_SI_ATTR_SI_ID;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("created"), sizeof("created")-1)){
		return SLIM_E_SI_ATTR_CREATED;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("si-expires"), sizeof("si-expires")-1)){
		return SLIM_E_SI_ATTR_SI_EXPIRES;
	}else if(slim_ss_streq_ss(in_s, in_len, SLIM_T("action"), sizeof("action")-1)){
		return SLIM_E_SI_ATTR_ACTION;
	}else{
		return SLIM_E_SI_ATTR_UNKNOWN;
	}
}

slim_bool
TSIItem_FindAttributeX(TSIItem *self, slim_pix in_pix, slim_int in_attr_id, slim_int *out_off, slim_int *out_len)
{
	slim_int i;
	TSIAttributes *attrs;
	TSIBox *box;
	box = TSIItem_LockItem(self, in_pix);
	if(box->uElement.fID != SLIM_E_SI_INDICATION){
		TSIItem_UnlockItem(self, in_pix);
		return slim_false;
	}

	attrs = TSIItem_LockItem(self, box->uIndication.fAttrs);
	for(i=0; i < attrs->fAttrNum; i++){
		if(in_attr_id == attrs->fAttrs[i].fID){
			*out_off = attrs->fAttrs[i].fValue.off;
			*out_len = attrs->fAttrs[i].fValue.len;
			TSIItem_UnlockItem(self, box->uIndication.fAttrs);
			TSIItem_UnlockItem(self, in_pix);
			return slim_true;
		}
	}
	TSIItem_UnlockItem(self, box->uIndication.fAttrs);
	TSIItem_UnlockItem(self, in_pix);
	return slim_false;
}

static slim_int
TSIContentHandler_StartDocument(TXMLContentHandler *in_self)
{
	TSIContentHandler *self = (TSIContentHandler*)in_self;
	TSIManager *simng = self->fSIManager;

	in_self->fUserData = (slim_opaque)TSIManager_SIItemNew(simng);/* ugh! */
	if(!in_self->fUserData)
		return SLIM_SAXHNDL_E_NOMEM;

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSIContentHandler_EndDocument(TXMLContentHandler *in_self)
{
	TSIContentHandler *self = (TSIContentHandler*)in_self;
	TSIManager *simng = self->fSIManager;
	if(simng->fNotifyProc)
		simng->fNotifyProc(simng, (slim_pix)in_self->fUserData, simng->fUserData);

	in_self->fUserData = (slim_opaque)slim_pix_nil; /* ugh! */
	return SLIM_SAXHNDL_E_OK;
}

static slim_pix
TSIItem_NewAttributes(TSIItem *self, slim_int in_attr_num)
{
	return TSIItem_NewItem(self, sizeof(TSIAttributes)+(in_attr_num-1)*sizeof(TSIAttrItem));
}

static slim_pix
TSIItem_NewElement(TSIItem *self, slim_int in_elem_type)
{
	slim_pix pix;
	TSIBox *box;

	pix = slim_pix_nil;
	switch(in_elem_type){
	case SLIM_E_SI_SI:
		pix = TSIItem_NewItem(self, sizeof(TSIBox_Element));
		break;
	case SLIM_E_SI_INDICATION:
		pix = TSIItem_NewItem(self, sizeof(TSIBox_Indication));
		self->fIndicationPix = pix;
		break;
	case SLIM_E_SI_INFO:
		pix = TSIItem_NewItem(self, sizeof(TSIBox_Info));
		break;
	case SLIM_E_SI_ITEM:
		pix =  TSIItem_NewItem(self, sizeof(TSIBox_Item));
		break;
	case SLIM_E_SI_UNKNOWN:
	default:
		SLIM_ASSERT(slim_false);
		pix = slim_pix_nil;
		break;
	}

	if(pix){
		box = TSIItem_LocateItem(self, pix);
		box->uElement.fID = in_elem_type;
		TSIItem_UnlocateItem(self, pix);
	}
	return pix;
}



static slim_bool
TSIItem_WriteContentString(TSIItem *self, slim_char *in_s, slim_int in_len)
{
	slim_int size, need_len;
	slim_char *p;
    slim_int i;
	
	if(in_len == 0)
		return slim_true;

	need_len = self->fContentStringLen + in_len;
	size = slim_vhandle_size(self->fContentString);
	if(size < need_len){
		if(!slim_vhandle_realloc(self->fContentString, SLIM_ROUNDUP_P2(need_len, SLIM_MEMORY_BSIZE)))
			return slim_false;
	}
	p = (slim_char *)slim_vhandle_locate(self->fContentString) + self->fContentStringLen;

    for (i = 0; i < in_len; i++) {
        if (in_s[i] < ' ') {
            *p++ = ' ';
        } else {
            *p++ = in_s[i];
        }
    }
	slim_vhandle_unlocate(self->fContentString);
	self->fContentStringLen += in_len;
	return slim_true;
}

static slim_bool
TSIItem_AppendAttrValue(TSIItem *self, slim_char *in_s, slim_int in_len, slim_offlen *out_offlen)
{
	out_offlen->off = self->fContentStringLen;
	if(!TSIItem_WriteContentString(self, in_s, in_len))
		return slim_false;
	out_offlen->len = in_len;
	return slim_true;
}

static slim_int
TSIItem_PrepareAttributes(TSIItem *self, slim_int in_elem_type, slim_pix in_pix, TXMLAttributes *in_attr)
{
	TSIBox *elem = TSIItem_LockItem(self, in_pix);
	slim_int i;
	TSIAttributes *attrs;
	slim_split_ss ss;

    if(elem->uElement.fID == SLIM_E_SI_ITEM){
        TSIItem_UnlockItem(self, in_pix);
        /* an item element has one class attribute */
        if(1 != TXMLAttributes_GetLength(in_attr)){
            return SLIM_E_GENERIC;
        }
        return SLIM_E_OK;
    }
	if(elem->uElement.fID != SLIM_E_SI_INDICATION){
		TSIItem_UnlockItem(self, in_pix);
		if(0 != TXMLAttributes_GetLength(in_attr)){
			/* invalid */
			return SLIM_E_GENERIC;
		}
		return SLIM_E_OK;
	}
	elem->uIndication.fContentOfflen.off = -1;
    elem->uIndication.fContentOfflen.len = 0;
	elem->uIndication.fAttrs = TSIItem_NewAttributes(self, TXMLAttributes_GetLength(in_attr));
	if(!elem->uIndication.fAttrs){
		TSIItem_UnlockItem(self, in_pix);
		return SLIM_E_NOMEM;
	}
	attrs = TSIItem_LockItem(self, elem->uIndication.fAttrs);
	attrs->fAttrNum = TXMLAttributes_GetLength(in_attr);
	TXMLAttributes_StartRead(in_attr);
	for( i=0; i < TXMLAttributes_GetLength(in_attr); i++){
		TXMLAttributes_GetLocalName(in_attr, i, &ss.s, &ss.len);
		attrs->fAttrs[i].fID = TSIElementAttr_FindSS(ss.s, ss.len);  
		TXMLAttributes_GetValue(in_attr, i, &ss.s, &ss.len);
		if(!TSIItem_AppendAttrValue(self, ss.s, ss.len, &attrs->fAttrs[i].fValue)){
			TXMLAttributes_EndRead(in_attr);
			TSIItem_UnlockItem(self, elem->uIndication.fAttrs);
			TSIItem_UnlockItem(self, in_pix);
			return SLIM_E_NOMEM;
		}
	}
	TXMLAttributes_EndRead(in_attr);
	TSIItem_UnlockItem(self, elem->uIndication.fAttrs);
	TSIItem_UnlockItem(self, in_pix);
	return SLIM_E_OK;
}



static slim_int
TSIContentHandler_StartElement(TXMLContentHandler *in_self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	slim_int elem_type, res;
	TSIContentHandler *self = (TSIContentHandler*)in_self;
	TSIManager *simng = self->fSIManager;
	slim_pix pix, pix1;
	TSIItem *siitem;
    TSIBox *box;

	pix1 =(slim_pix)TXMLContentHandler_GetUserData(in_self); 
	siitem  = TSIManager_LockItem(simng, pix1);

	elem_type = TSIElement_FindSS(in_localname->s, in_localname->len);
	if(elem_type == SLIM_E_SI_UNKNOWN){
		TSIManager_UnlockItem(simng, pix1);
		return SLIM_SAXHNDL_E_PARSE;
	}
    box = TSIItem_LockItem(siitem, siitem->fCurrentPix);
    if(box->uElement.fID == SLIM_E_SI_INDICATION){
        TSIItem_UnlockItem(siitem, siitem->fCurrentPix);
        TSIManager_UnlockItem(simng, pix1);
        return SLIM_SAXHNDL_E_PARSE;
    }
	TSIItem_UnlockItem(siitem, siitem->fCurrentPix);
    
	pix = TSIItem_NewElement(siitem, elem_type);
	if(!pix){
		TSIManager_UnlockItem(simng, pix1);
		return SLIM_SAXHNDL_E_NOMEM;
	}


	res = TSIItem_PrepareAttributes(siitem, elem_type, pix, in_attr);
	if(res != SLIM_E_OK){
		TSIManager_UnlockItem(simng, pix1);
		if(res == SLIM_E_NOMEM)
			return SLIM_SAXHNDL_E_NOMEM;
		return SLIM_SAXHNDL_E_PARSE;
	}

	TSIItem_ChainChildLast(siitem, siitem->fCurrentPix, pix);
	siitem->fCurrentPix = pix;

	TSIManager_UnlockItem(simng, pix1);
	
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSIContentHandler_EndElement(TXMLContentHandler *in_self, slim_split_ss *in_uri, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	TSIContentHandler *self = (TSIContentHandler*)in_self;
	TSIManager *simng = self->fSIManager;
	slim_pix pix1 =(slim_pix)TXMLContentHandler_GetUserData(in_self); 
	TSIItem *si = TSIManager_LockItem(simng, pix1);
    TSIBox *box = TSIItem_LockItem(si, si->fCurrentPix);

    if(box->uElement.fID == SLIM_E_SI_INDICATION){
        if (box->uIndication.fContentOfflen.off == -1) {
            box->uIndication.fContentOfflen.off = 0;
            SLIM_ASSERT(box->uIndication.fContentOfflen.len == 0);
        }
    }
	TSIItem_UnlockItem(si, si->fCurrentPix);
	si->fCurrentPix =  TSIItem_ParentItem(si, si->fCurrentPix);
	if(!si->fCurrentPix){
		TSIManager_UnlockItem(simng, pix1);
		return SLIM_SAXHNDL_E_PARSE;
	}
	
	TSIManager_UnlockItem(simng, pix1);
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSIContentHandler_Characters(TXMLContentHandler *in_self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	TSIContentHandler *self = (TSIContentHandler*)in_self;
	TSIManager *simng = self->fSIManager;
	slim_pix pix1 = (slim_pix)TXMLContentHandler_GetUserData(in_self); 
	TSIItem *si = TSIManager_LockItem(simng, pix1);
	TSIBox *box = TSIItem_LockItem(si, si->fCurrentPix);

	if(box->uElement.fID != SLIM_E_SI_INDICATION){
		TSIItem_UnlockItem(si, si->fCurrentPix);
		TSIManager_UnlockItem(simng, pix1);
		/* may be just crriage return, ignore it.  */
		return SLIM_SAXHNDL_E_OK;
	}
    if (box->uIndication.fContentOfflen.off == -1) {
        box->uIndication.fContentOfflen.off = si->fContentStringLen;
    }
	if(!TSIItem_WriteContentString(si, in_str+in_off, in_len)){
		TSIItem_UnlockItem(si, si->fCurrentPix);
		TSIManager_UnlockItem(simng, pix1);
		return SLIM_SAXHNDL_E_NOMEM;
	}
	box->uIndication.fContentOfflen.len += in_len;
	TSIItem_UnlockItem(si, si->fCurrentPix);
	TSIManager_UnlockItem(simng, pix1);

	return SLIM_SAXHNDL_E_OK;
}

static void
TSIContentHandler_Init(TSIContentHandler *self, TSIContentHandlerClass *in_class, TSIManager *in_push_si)
{
	TXMLContentHandler_Init(&self->fBase, &in_class->fBase, (slim_opaque)slim_pix_nil);
	self->fSIManager = in_push_si;
}

static void
TSIContentHandler_Tidy(TSIContentHandler *self)
{
	TXMLContentHandler_Tidy(&self->fBase);
}


static void
SIContentHandler_Initialize(TSIContentHandlerClass *in_class)
{
	XMLContentHandler_Initialize(&in_class->fBase);
	in_class->fBase.fStartDocument = TSIContentHandler_StartDocument;
	in_class->fBase.fEndDocument = TSIContentHandler_EndDocument;
	in_class->fBase.fStartElement = TSIContentHandler_StartElement;
	in_class->fBase.fEndElement = TSIContentHandler_EndElement;
	in_class->fBase.fCharacters = TSIContentHandler_Characters;
}

static void
SIContentHandler_Finalize(TSIContentHandlerClass *in_class)
{
	XMLContentHandler_Finalize(&in_class->fBase);
}

static slim_bool
TSIItem_Initialize(TSIItem *self)
{
	slim_pix pix;
	if(!TSIItem_TreeInitialize(self)){
		return slim_false;
	}
	self->fContentString = slim_vhandle_alloc(SLIM_MEMORY_BSIZE);
	if(!self->fContentString){
		TSIItem_TreeFinalize(self);
		return slim_false;
	}
	self->fContentStringLen = 0;
	pix = TSIItem_NewItem(self, 1);
	if(!pix){
		TSIItem_TreeFinalize(self);
		slim_vhandle_free(self->fContentString);
		return slim_false;
	}
	TSIItem_SetRoot(self, pix);
	self->fCurrentPix = pix;

	return slim_true;
}

static void
TSIItem_Finalize(TSIItem *self)
{
	TSIItem_TreeFinalize(self);
	slim_vhandle_free(self->fContentString);
}

static slim_pix
TSIManager_SIItemNew(TSIManager *self)
{
	slim_pix pix;
	TSIItem *siitem;
	slim_bool res;

	pix = TSIManager_NewItem(self);
	if(!pix)
		return slim_pix_nil;

	siitem = TSIManager_LockItem(self, pix);
	res = TSIItem_Initialize(siitem);
	TSIManager_UnlockItem(self, pix);

	if(!res){
		TSIManager_Remove(self, pix);
		return slim_pix_nil;
	}
	TSIManager_ChainLast(self, pix);

	return pix;
}


/* API */

slim_bool
TSIManager_Initialize(TSIManager *self, SIReadyNotifyProc in_proc, SIActivateProc in_activvate_proc, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
	self->fNotifyProc = in_proc;
	self->fActivateProc = in_activvate_proc;
	SIContentHandler_Initialize(&self->fHandlerClass);
	TSIContentHandler_Init(&self->fHandler, &self->fHandlerClass, self);
	return TSIManager_ListInitialize(self);
}

static void
TSIManager_ActivateX(TSIManager *self, slim_pix in_pix, TSIItem *in_item)
{
	
	if(self->fActivateProc)
		self->fActivateProc(self, in_pix, in_item, self->fUserData);
}

void
TSIManager_Activate(TSIManager *self, slim_pix in_pix)
{
	TSIItem *item = TSIManager_LockItem(self, in_pix);
	TSIManager_ActivateX(self, in_pix, item);
	TSIManager_UnlockItem(self, in_pix);
}

void
TSIManager_DeleteItem(TSIManager *self, slim_pix in_pix)
{
	TSIItem *item = TSIManager_LockItem(self, in_pix);
	TSIItem_Finalize(item);
	TSIManager_UnlockItem(self, in_pix);
	TSIManager_Remove(self, in_pix);
}

void
TSIManager_Finalize(TSIManager *self)
{
	TSIListVisit visit;
	TSIItem *item;

	if(TSIManager_BeginVisit(self, slim_pix_nil, &visit)){
		item = TSIManager_VisitFirst(self, &visit);
		while(item){
			TSIItem_Finalize(item);
			item = TSIManager_VisitNext(self, &visit);
		}
		TSIManager_EndVisit(self, &visit);
	}
	TSIManager_ListFinalize(self);

	TSIContentHandler_Tidy(&self->fHandler);
	SIContentHandler_Finalize(TSIContentHandler_Class(&self->fHandler));
}

/* WBXML related */

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_WBXML_SITagToken[] = {
	/* 5 */ SLIM_T("si"),
	/* 6 */ SLIM_T("indication"),
	/* 7 */ SLIM_T("info"),
	/* 8 */ SLIM_T("item")
};

typedef struct TWBXML_SIAttrStartToken_ TWBXML_SIAttrStartToken;
struct TWBXML_SIAttrStartToken_ {
	slim_char * fName;
	slim_char * fValPrefix;
};

SLIM_PRIVATE SLIM_ROM TWBXML_SIAttrStartToken cSlim_WBXML_SIAttrStartToken[] = {
	/* 5 */ { SLIM_T("action"), SLIM_T("signal-none") },
	/* 6 */ { SLIM_T("action"), SLIM_T("signal-low") },
	/* 7 */ { SLIM_T("action"), SLIM_T("signal-medium") },
	/* 8 */ { SLIM_T("action"), SLIM_T("signal-high") },
	/* 9 */ { SLIM_T("action"), SLIM_T("delete") },
	/* A */ { SLIM_T("created"), SLIM_T("") },
	/* B */ { SLIM_T("href"), SLIM_T("") },
	/* C */ { SLIM_T("href"), SLIM_T("http://") },
	/* D */ { SLIM_T("href"), SLIM_T("http://www.") },
	/* E */ { SLIM_T("href"), SLIM_T("https://") },
	/* F */ { SLIM_T("href"), SLIM_T("https://www.") },
	/* 10 */ { SLIM_T("si-expires"), SLIM_T("") },
	/* 11 */ { SLIM_T("si-id"), SLIM_T("") },
	/* 12 */ { SLIM_T("class"), SLIM_T("") }
};

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cSlim_WBXML_SIAttrValToken[] = {
	/* 85 */ SLIM_T(".com/"),
	/* 86 */ SLIM_T(".edu/"),
	/* 87 */ SLIM_T(".net/"),
	/* 88 */ SLIM_T(".org/")
};

static slim_bool
TSITokenResolver_GetTagString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *str;

	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0)
		return slim_false;
	if(inout_arg->fID < 0x05 || 0x08 < inout_arg->fID)
		return slim_false;

	str = (slim_char *)cSlim_WBXML_SITagToken[inout_arg->fID - 0x05];
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, slim_strlen(str));
	inout_arg->fOutput.fAllocated = slim_false;
	return slim_true;
}

static slim_bool
TSITokenResolver_GetAttrStartString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	TWBXML_SIAttrStartToken *token;

	inout_arg->fOutput.fCharSet =  SLIM_CHARSET_US_ASCII;
	inout_arg->fValPrefix.fCharSet =  SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0)
		return slim_false;
	if(inout_arg->fID < 0x05
	   || SLIM_ARRAYSIZE(cSlim_WBXML_SIAttrStartToken) + 0x05 <= inout_arg->fID)
		return slim_false;

	token = (TWBXML_SIAttrStartToken *)&cSlim_WBXML_SIAttrStartToken[inout_arg->fID - 0x05];
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, token->fName, slim_strlen(token->fName));
	SLIM_SPLIT_SS_SET(inout_arg->fValPrefix.fString, token->fValPrefix, slim_strlen(token->fValPrefix));
	inout_arg->fOutput.fAllocated = slim_false;
	inout_arg->fValPrefix.fAllocated = slim_false;
	return slim_true;
}

static slim_bool
TSITokenResolver_GetAttrValString(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	slim_char *str;

	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	if(inout_arg->fPage != 0)
		return slim_false;
	if(inout_arg->fID < 0x85 || 0x88 < inout_arg->fID)
		return slim_false;

	str = (slim_char *)cSlim_WBXML_SIAttrValToken[inout_arg->fID - 0x85];
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, str, slim_strlen(str));
	inout_arg->fOutput.fAllocated = slim_false;
	return slim_true;
}

static slim_int
TSITokenResolver_FormatOpaqueAttrVal(TWBXMLTokenResolver *in_self, TWBXMLTokenResolverArg *inout_arg)
{
	static const slim_byte string_index[7] = { 0, 2, 5, 8, 11, 14, 17 };
	slim_int i;
	slim_char *time_string;
	slim_int attr_id;

	/* This function formats %Datetime; data into the format specified in
	   WAP-167-ServiceInd Chapter 5.2.1 which is based on ISO8601.
	   slim_time_format supports the format, however, we decode it by
	   ourselves to simplify the code. */

	attr_id = TSIElementAttr_FindSS(inout_arg->fOpaque.fAttrName.s, inout_arg->fOpaque.fAttrName.len);
	if (attr_id != SLIM_E_SI_ATTR_CREATED && attr_id != SLIM_E_SI_ATTR_SI_EXPIRES)
		return SLIM_E_INVAL;

	/* Refer to WAP-167-ServiceInd Chapter 8.2.2 Encoding of DateTime */
	time_string = slim_memory_alloc(20);
	if (time_string == slim_nil)
		return SLIM_E_NOMEM;
	slim_strncpy(time_string, SLIM_T("0000-00-00T00:00:00Z"), 20);
	/* We check seven bytes here, that is against the specification.
	   It says the length of the data is six bytes and the second is
	   always 00. */
	for (i = 0; i < SLIM_ARRAYSIZE(string_index) && i < inout_arg->fOpaque.fLen; i++) {
		slim_int index = string_index[i];
		slim_int value = inout_arg->fOpaque.fData[i];
		slim_int high_nibble = ((value >> 4) & 0x0f);
		slim_int low_nibble = value & 0x0f;
		if (high_nibble >= 10 || low_nibble >= 10) {
			slim_memory_free(time_string);
			return SLIM_E_INVAL;
		}
		time_string[index]     = (slim_char)(SLIM_C('0') + high_nibble);
		time_string[index + 1] = (slim_char)(SLIM_C('0') + low_nibble);
	}
	
	SLIM_SPLIT_SS_SET(inout_arg->fOutput.fString, time_string, 20);
	inout_arg->fOutput.fAllocated  = slim_true;
	inout_arg->fOutput.fCharSet = SLIM_CHARSET_US_ASCII;
	
	return SLIM_E_OK;
}

static slim_bool
TSITokenResolver_SetPublicID(TWBXMLTokenResolver *in_self, slim_char *in_s, slim_int in_len)
{
	return slim_ss_streq_cs(in_s, in_len, WBXMLTokenizer_GetWellKnownPublicID(3+2)); /* ugh! whats -2!? */
}


void
TSITokenResolver_Init(TSITokenResolver *self, TSITokenResolverClass *in_class, slim_opaque in_userdata)
{
	TWBXMLTokenResolver_Init(&self->fBase, &in_class->fBase, in_userdata);
}

void
SITokenResolver_Initialize(TSITokenResolverClass *in_class)
{
	WBXMLTokenResolver_Initialize(&in_class->fBase);
	in_class->fBase.fSetPublicID = TSITokenResolver_SetPublicID;
	in_class->fBase.fGetTagString = TSITokenResolver_GetTagString;
	in_class->fBase.fGetAttrStartString = TSITokenResolver_GetAttrStartString;
	in_class->fBase.fGetAttrValString = TSITokenResolver_GetAttrValString;
	in_class->fBase.fFormatOpaqueAttrVal = TSITokenResolver_FormatOpaqueAttrVal;
}

void
SITokenResolver_Finalize(TSITokenResolverClass *in_class)
{
}


#ifdef SLIM_CONFIG_DEBUG
static void
debug_box(TSIItem *self, TSIBox *in_box, slim_int in_depth)
{
	slim_int i;
	TSIAttributes *attrs;
	slim_char *s;
	switch(in_box->uElement.fID){
	case SLIM_E_SI_SI:
		SLIM_DP(("%d: <si>", in_depth));
		break;
	case SLIM_E_SI_INDICATION:
		SLIM_DP(("%d: <indication>", in_depth));
		attrs = TSIItem_LockItem(self, in_box->uIndication.fAttrs);
		s = TSIItem_LockContentString(self, 0);
		for(i=0; i < attrs->fAttrNum; i++){
			switch(attrs->fAttrs[i].fID){
			case SLIM_E_SI_ATTR_HREF:
				SLIM_DP(("attr: href"));
				break;
			case SLIM_E_SI_ATTR_SI_ID:
				SLIM_DP(("attr: si_id"));
				break;
			case SLIM_E_SI_ATTR_CREATED:
				SLIM_DP(("attr: created"));
				break;
			case SLIM_E_SI_ATTR_SI_EXPIRES:
				SLIM_DP(("attr: expires"));
				break;
			case SLIM_E_SI_ATTR_ACTION:
				SLIM_DP(("attr: action"));
				break;
			case SLIM_E_SI_ATTR_UNKNOWN:
				SLIM_DP(("attr: unknown"));
				break;

			}
			SLIM_DP(("val: %.*s", attrs->fAttrs[i].fValue.len, s+attrs->fAttrs[i].fValue.off));
		}
		SLIM_DP(("content: %.*s", in_box->uIndication.fContentOfflen.len, s+in_box->uIndication.fContentOfflen.off));
		TSIItem_UnlockContentString(self);
		TSIItem_UnlockItem(self, in_box->uIndication.fAttrs);
		break;
	case SLIM_E_SI_INFO:
		SLIM_DP(("%d: <info>", in_depth));
		break;
	case SLIM_E_SI_ITEM:
		SLIM_DP(("%d: <item>", in_depth));
		break;
	case SLIM_E_SI_UNKNOWN:
		SLIM_DP(("%d: <unknown>", in_depth));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}
void
TSIItem_DebugDump(TSIItem *self)
{
	TSIItemTraverse trav;
	slim_pix root, pix;
	slim_int dir;
	slim_int depth;
	TSIBox *box;
	root = TSIItem_Root(self);
	
	depth = 0;
	TSIItemTraverse_Initialize(&trav, root, SLIM_DOWN);
	while(slim_true){
		if(TSIItemTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TSIItemTraverse_Next(&trav, self, &pix, &dir);
		if(dir == SLIM_DOWN && pix != root){
			box = TSIItem_LockItem(self, pix);
			debug_box(self, box, depth);
			TSIItem_UnlockItem(self, pix);
			depth++;
		}
		if(dir==SLIM_UP){
			depth--;
		}
	}
}

void
TSIManager_DebugDump(TSIManager *self)
{
	TSIListVisit visit;
	TSIItem *item;

	if(TSIManager_BeginVisit(self, slim_pix_nil, &visit)){
		item = TSIManager_VisitFirst(self, &visit);
		while(item){
			TSIItem_DebugDump(item);
			item = TSIManager_VisitNext(self, &visit);
		}
		TSIManager_EndVisit(self, &visit);
	}
}
#endif


