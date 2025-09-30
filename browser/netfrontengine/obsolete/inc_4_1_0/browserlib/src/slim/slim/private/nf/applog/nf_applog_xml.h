/*
	private / nf_applog_xml.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef NF_APPLOG_XML_H_PRIVATE
#define NF_APPLOG_XML_H_PRIVATE

#include <slim/slim.h>
#include <slim/private/nf/applog/nf_applog.h>
#include <slim/private/nf/applog/applogat.h>
#include <slim/private/nf/applog/applogatid.h>
#include <slim/private/nf/applog/applogel.h>
#include <slim/private/nf/applog/applogelid.h>

SLIM_BEGIN_C_LINKAGE

enum {
	SLIM_APPLOG_XML_PARSER_STATE_NONE = 0,
	SLIM_APPLOG_XML_PARSER_STATE_LOG,
	SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY,
	SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_URL,
	SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MAXIMIZE,
	SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_ALERT,
	SLIM_APPLOG_XML_PARSER_STATE_LOG_ENTRY_MINTHRESHOLD,
	SLIM_APPLOG_XML_PARSER_STATE_FINISHED,
	SLIM_APPLOG_XML_PARSER_STATES
};

enum {
	SLIM_APPLOG_XML_TREE_ROOT = 0 ,
	SLIM_APPLOG_XML_TREE_ENTRY
};

#define TAppLogXMLTree TTree
#define TAppLogXMLTree_Initialize(tree) TTree_Initialize((tree))
#define TAppLogXMLTree_Finalize(tree) TTree_Finalize((tree))

struct TAppLogBaseTreeItem_ {
	slim_int fType;/*SLIM_APPLOG_XML_TREE_xxx*/
};
typedef struct TAppLogBaseTreeItem_ TAppLogBaseTreeItem;

struct TAppLogEntryTreeItem_ {
	TAppLogBaseTreeItem fBase;
	TString fId;
	TURLString fURL;
	slim_int fMaxSize;
	slim_int fAlertSize;
	slim_int fMinThreshold;
};
typedef struct TAppLogEntryTreeItem_ TAppLogEntryTreeItem;

union TAppLogXMLParser_TreeItem {
	TAppLogBaseTreeItem uBase;
	TAppLogEntryTreeItem uEntry;
};
typedef union TAppLogXMLParser_TreeItem TAppLogXMLTreeItem;

#define TAppLogXMLParser_TreeItemLock(self,pix) ((TAppLogXMLTreeItem *)TTree_LockItem((self)->fAppLogXMLTree,(pix)))
#define TAppLogXMLParser_TreeItemUnlock(self,pix) TTree_UnlockItem((self)->fAppLogXMLTree,(pix))
#define TAppLogXMLParser_TreeItemLocate(self,pix) ((TAppLogXMLTreeItem *)TTree_LocateItem((self)->fAppLogXMLTree,(pix)))
#define TAppLogXMLParser_TreeItemUnlocate(self,pix) TTree_UnlocateItem((self)->fAppLogXMLTree,(pix))
#define TAppLogXMLParser_TreeNewItem(self,size) TTree_NewItem((self)->fAppLogXMLTree,(size))
#define TAppLogXMLParser_TreeChainChildLast(self,parent,pix) TTree_ChainChildLast((self)->fAppLogXMLTree,(parent),(pix))
#define TAppLogXMLParser_TreeRoot(self) TTree_Root((self)->fAppLogXMLTree)
#define TAppLogXMLParser_TreeParent(self,pix) TTree_Parent((self)->fAppLogXMLTree,(pix))
#define TAppLogXMLParser_TreeFirstChild(self,pix) TTree_FirstChild((self)->fAppLogXMLTree,(pix))
#define TAppLogXMLParser_TreeNext(self,pix) TTree_Next((self)->fAppLogXMLTree,(pix))
#define TAppLogXMLParser_TreeSetRoot(self,pix) TTree_SetRoot((self)->fAppLogXMLTree,(pix))
#define TAppLogXMLParser_TreeTidyRemove(self,pix) TTree_TidyRemove((self)->fAppLogXMLTree,(pix),AppLogXMLParser_TidyAppLogXMLTree,slim_nil)
#define TAppLogXMLParser_TreeListLength(self,pix) TAppLogXMLTree_ListLength((self)->fAppLogXMLTree,(pix))

#define TAppLogXMLTree_ItemLock(self,pix) ((TAppLogXMLTreeItem *)TTree_LockItem((self),(pix)))
#define TAppLogXMLTree_ItemUnlock(self,pix) TTree_UnlockItem((self),(pix))
#define TAppLogXMLTree_FirstChild(self,pix) TTree_FirstChild((self),(pix))
#define TAppLogXMLTree_Next(self,pix) TTree_Next((self),(pix))
slim_int TAppLogXMLTree_ListLength(TAppLogXMLTree *self, slim_pix in_root);

void AppLogXMLParser_Initialize(TAppLogXMLParserClass *in_class);
void AppLogXMLParser_Finalize(TAppLogXMLParserClass *in_class);
slim_bool TAppLogXMLParser_Initialize(TAppLogXMLParser *self, TAppLogXMLParserClass *in_class, TAppLogXMLTree *in_tree);
void TAppLogXMLParser_Finalize(TAppLogXMLParser *self);
slim_int TAppLogXMLParser_Parse(TAppLogXMLParser *self, slim_char *in_str, slim_int in_len, slim_int in_charset);

SLIM_END_C_LINKAGE

#endif /*NF_APPLOG_XML_H_PRIVATE*/
