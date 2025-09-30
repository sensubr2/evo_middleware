/*
	download.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef NF_DOWNLOAD_H_PRIVATE
#define NF_DOWNLOAD_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define SLIM_NF_BRDWNLDR_ITEM_TIDIED			0x00000000
#define SLIM_NF_BRDWNLDR_ITEM_DORMANT			0x00000001
#define SLIM_NF_BRDWNLDR_ITEM_WAITREQ			0x00000002
#define SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD			0x00000003
#define SLIM_NF_BRDWNLDR_ITEM_NEEDCONSUME		0x00000004
#define SLIM_NF_BRDWNLDR_ITEM_WAITDELETE		0x00000005

#define SLIM_NF_BRDWNLDR_ITEM_STATES			0x00000006
#define SLIM_NF_BRDWNLDR_ITEM_STATE_MASK		0x0000000F

#define SLIM_NF_BRDWNLDR_FLAG_WAITREPLY			0x00000010
#define SLIM_NF_BRDWNLDR_FLAG_COMPLETE			0x00000020
#define SLIM_NF_BRDWNLDR_FLAG_ERROR				0x00000040
#define SLIM_NF_BRDWNLDR_FLAG_NOT_RESUMABLE		0x00000080

#define SLIM_NF_BRDWNLDR_ITEM_AGAIN             0x00001000 

#define TDownloader_NewItem(self,size) (TDataArena_NewItem((self)->fDataArena,(size)))
#define TDownloader_FirstChild(self,pix) (TDataArena_FirstChild((self)->fDataArena,(pix)))
#define TDownloader_NextItem(self,pix) (TDataArena_NextItem((self)->fDataArena,(pix)))
#define TDownloader_RemoveItem(self,pix) {TDataArena_RemoveItem((self)->fDataArena,(pix));}
#define TDownloader_LockItem(self,pix) (TDataArena_LockItem((self)->fDataArena,(pix)))
#define TDownloader_UnlockItem(self,pix) (TDataArena_UnlockItem((self)->fDataArena,(pix)))
#define TDownloader_LocateItem(self,pix) (TDataArena_LocateItem((self)->fDataArena,(pix)))
#define TDownloader_UnlocateItem(self,pix) (TDataArena_UnlocateItem((self)->fDataArena,(pix)))
#define TDownloader_ChainChildLast(self,parent,pix) (TDataArena_ChainChildLast((self)->fDataArena,(parent),(pix)))

#define TDownloadItem_State(self)				((self)->fFlag & SLIM_NF_BRDWNLDR_ITEM_STATE_MASK)
#define TDownloadItem_SetState(self, state)		((self)->fFlag = (((self)->fFlag & ~SLIM_NF_BRDWNLDR_ITEM_STATE_MASK) | (state)))

SLIM_END_C_LINKAGE

#endif
