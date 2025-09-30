/*
	conthndl.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONTENT_HANDLER_H_PRIVATE
#define SLIM_CONTENT_HANDLER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*
 * ContentHandler
 */

#define ContentHandler_LockItem(self,pix) TDataArena_LockItem((self)->fDataArena,(pix))
#define ContentHandler_UnlockItem(self,pix) TDataArena_UnlockItem((self)->fDataArena,(pix))
#define ContentHandler_LocateItem(self,pix) TDataArena_LocateItem((self)->fDataArena,(pix))
#define ContentHandler_UnlocateItem(self,pix) TDataArena_UnlocateItem((self)->fDataArena,(pix))

SLIM_END_C_LINKAGE

#endif




