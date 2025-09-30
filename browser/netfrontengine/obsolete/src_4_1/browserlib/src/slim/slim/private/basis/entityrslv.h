/*
	entityrslv.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_ENTITY_RESOLVER_H_PRIVATE
#define SLIM_ENTITY_RESOLVER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define TCDATAEntityResolver_NewEntry(self) TTree_ZeroNewItem(&(self->fTree), sizeof(TCDATAEntityResolverEntry))
#define TCDATAEntityResolver_RemoveEntry(self, pix) TTree_Remove(&(self->fTree), (pix))
#define TCDATAEntityResolver_AppendEntry(self, pix) TTree_ChainChildLast(&(self->fTree), (self->fRoot), (pix))
#define TCDATAEntityResolver_FirstEntry(self) TTree_FirstChild(&(self->fTree), (self->fRoot))
#define TCDATAEntityResolver_NextEntry(self, pix) TTree_Next(&(self->fTree), (pix))
#define TCDATAEntityResolver_LockEntry(self, pix) (TCDATAEntityResolverEntry *)TTree_LockItem(&(self->fTree), (pix))
#define TCDATAEntityResolver_UnlockEntry(self, pix) TTree_UnlockItem(&(self->fTree), (pix))
#define TCDATAEntityResolver_LocateEntry(self, pix) (TCDATAEntityResolverEntry *)TTree_LocateItem(&(self->fTree), (pix))
#define TCDATAEntityResolver_UnlocateEntry(self, pix) TTree_UnlocateItem(&(self->fTree), (pix))
#define TCDATAEntityResolver_FindEntry(self, ext_key, val) (slim_pix)THash_Find1(&(self->fHash), (slim_opaque)(ext_key), (val))
#define TCDATAEntityResolver_InsertEntry(self, pix, entry, val) THash_Insert1(&(self->fHash), (slim_opaque)(pix), (entry), (val))
#define TCDATAEntityResolver_RemoveHashEntry(self, pix) THash_Remove1(&(self->fHash), (slim_opaque)(pix))

SLIM_END_C_LINKAGE
#endif
