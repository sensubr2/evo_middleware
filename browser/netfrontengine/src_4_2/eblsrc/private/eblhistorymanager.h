/*
	eblhistorymanager.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblhistorymanager.h
*	\brief EBLHistoryManager.h
*/

#ifndef EBL_HISTORYMANAGER_H
#define EBL_HISTORYMANAGER_H



#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"
#include "eblbookmarkmanager.h"

typedef struct sEBLBookmarkManager_ hEBLHistoryManager;
typedef struct sEBLBookmark_ hEBLHistoryItem;

slim_bool EBLHistoryManager_setMaxHistory(hEBLHistoryManager self,
										  slim_int in_maxItems);

slim_int EBLHistoryManager_addHistory(hEBLHistoryManager self,
									  slim_char* in_url, slim_char* in_title,
									  slim_char* in_customValueOne,
									  slim_bool append);

slim_int EBLHistoryManager_CheckAlreadyInserted(hEBLHistoryManager self,
											 	slim_char* in_url);

void EBLHistoryManager_deleteHistory(hEBLHistoryManager self, slim_int in_id);

slim_int EBLHistoryManager_getFirstHistoryItem(hEBLHistoryManager self,
		 slim_char *out_url, slim_int* in_out_urlLen, slim_char* out_title,
		 slim_int* in_out_title, slim_char* out_customValueOne,
		 slim_int* in_out_customValueOneLength);

slim_int EBLHistoryManager_getNextHistoryItem(hEBLHistoryManager self,
		 slim_char* out_url, slim_int* in_out_urlLen, slim_char* out_title,
		 slim_int* in_out_titleLength, slim_char* out_customValueOne,
		 slim_int* in_out_customValueOneLength);

slim_bool EBLHistoryManager_updateHistoryItem(hEBLHistoryManager self,
		  slim_int in_id, slim_char* in_customValue);

slim_bool EBLHistoryManager_deleteHistoryItem(hEBLHistoryManager self,
	 	  slim_int in_id);
void EBLHistoryManager_deleteAllHistoryItems(hEBLHistoryManager self);
slim_int EBLHistoryManager_saveFile(hEBLHistoryManager self);
slim_int EBLHistoryManager_getFirstHistoryItem(hEBLHistoryManager self,
		 slim_char* in_out_url, slim_int* in_out_urlLen,
		 slim_char* in_out_title, slim_int* in_out_titleLen,
		 slim_char* in_out_customValue, slim_int* in_out_customValueLength);

slim_int EBLHistoryManager_getCount(hEBLHistoryManager self);



#endif
