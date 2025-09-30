/*
	ezhistorymanager.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#include "eblprivate.h"
#include "eblhistorymanager.h"
#include "eblsecurefilemanager.h"


slim_int EBLHistoryManager_CheckAlreadyInserted(hEBLHistoryManager self,
											 	slim_char* in_url)
{
	slim_int			ret = -1;
	slim_int			max;
	hEBLHistoryManager	*iself;
	slim_pix			pix;
	slim_int			i;
	hEBLHistoryItem		historyItem;
	hEBLHistoryItem		*ihistoryItem;
	sEBLCategory		*iCategories;
	slim_char		*tmpStr;
	/*slim_handle			tmpStrHandle;*/
	
	iself = slim_handle_lock((slim_handle)&self);
	iCategories = slim_handle_lock(iself->fCategories);

	/* if current element is already inserted, move it to front */
	max = EBLList_length(&iCategories[0].fBookmarks);
	for (i = 0; i < max; i++)
	{
		pix = EBLList_nth(&iCategories[0].fBookmarks, i);
	
		if (pix != 0)
		{
		
			EBLList_getItem(&iCategories[0].fBookmarks, pix,
							&historyItem);

			ihistoryItem = slim_handle_lock((slim_handle)&historyItem);
				
			tmpStr = TString_Lock(ihistoryItem->fURL);
			if (slim_strcmp(tmpStr, in_url) == 0)
			{
				EBLList_chainFirst(&iCategories[0].fBookmarks, pix);
				ret = (slim_int)pix;
				break;
			}

			TString_Unlock(ihistoryItem->fURL);
			slim_handle_unlock((slim_handle)&historyItem);
		}
	}	

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock((slim_handle)&self);
	return ret;
}

slim_bool EBLHistoryManager_setMaxHistory(hEBLHistoryManager self,
										  slim_int in_maxNumber)
{
	slim_bool			ret = slim_false;
	sEBLBookmarkManager* iself;

	iself = slim_handle_lock((slim_handle)&self);

	if (EBLHistoryManager_getCount(self) <= in_maxNumber)
	{
		iself->fMaxNumberOfHistoryItems = in_maxNumber;
		ret = slim_true;
	}

	slim_handle_unlock((slim_handle)&self);

	return ret;
}

slim_int EBLHistoryManager_addHistory(hEBLHistoryManager self,
		 slim_char* in_url, slim_char* in_title, slim_char* in_customValue,
		 slim_bool append)
{

	(void)append;
    return EBLBookmarkCategoryManager_addBookmark((hEBLBookmarkManager)&self,
												in_url, in_title,
												slim_nil, 0,
		   										in_customValue,
												slim_nil, slim_nil, slim_false);
}

slim_bool EBLHistoryManager_updateHistoryItem(hEBLHistoryManager self,
		  slim_int in_id, slim_char* in_customValue)
{

	return EBLBookmarkCategoryManager_updateBookmark((hEBLBookmarkManager)&self,
		   &in_id, slim_nil, slim_nil, slim_nil, 0, 0, in_customValue,
		   slim_nil, slim_nil);
}

slim_bool EBLHistoryManager_deleteHistoryItem(hEBLHistoryManager self,
										 slim_int in_id)
{
  
	return EBLBookmarkCategoryManager_deleteBookmark((hEBLBookmarkManager)&self,
												     in_id, 0);
}

void EBLHistoryManager_deleteAllHistoryItems(hEBLHistoryManager self)
{
	EBLBookmarkCategoryManager_deleteAllBookmarksOfCategory
		   ((hEBLBookmarkManager)&self, 0);
}

slim_int EBLHistoryManager_getFirstHistoryItem(hEBLHistoryManager self,
		 slim_char* in_out_url, slim_int* in_out_urlLen,
		 slim_char* in_out_title, slim_int* in_out_titleLen,
		 slim_char* in_out_customValue, slim_int* in_out_customValueLen)
{

	return EBLBookmarkCategoryManager_getFirstBookmark
			((hEBLBookmarkManager)&self, in_out_url, in_out_urlLen, in_out_title,
			in_out_titleLen, slim_nil, 0, 0, in_out_customValue,
			in_out_customValueLen, slim_nil, 0, slim_nil, 0);
}

slim_int EBLHistoryManager_getNextHistoryItem(hEBLHistoryManager self,
											slim_char* in_out_url,
											slim_int* in_out_urlLen,
											slim_char* in_out_title,
											slim_int* in_out_titleLen,
											slim_char* in_out_customValue,
											slim_int* in_out_customValueLen)
{
	return EBLBookmarkCategoryManager_getNextBookmark((hEBLBookmarkManager)&self,
		   in_out_url, in_out_urlLen, in_out_title, in_out_titleLen, slim_nil,
		   0, 0, in_out_customValue, in_out_customValueLen, slim_nil, 0,
		   slim_nil, 0);
}

slim_int EBLHistoryManager_getCount(hEBLHistoryManager self)
{
	return EBLBookmarkManager_countBookmarks((hEBLBookmarkManager)&self, 0);
}

slim_int EBLHistoryManager_saveFile(hEBLHistoryManager self)
{		   
	return EBLBookmarkCategoryManager_SaveFiles((hEBLBookmarkManager)&self, 0);
}

