/*
	eblbookmarkmanager.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#include "eblprivate.h"
#include "eblbookmarkmanager.h"

#ifdef EBL_USE_SECUREFILE_MANAGER
#include "eblsecurefilemanager.h"
#endif

#ifdef EBL_USE_SETTINGS_MANAGER
#include "eblsettingsmanager.h"
#endif

 
slim_bool EBLBookmarkCategoryManager_Register_BookmarkManager
		  (hEBLBookmarkManager in_bookmarkmanager, hEBL self)
{
	slim_bool ret = slim_true;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL* iself;
	if (in_bookmarkmanager == slim_nil)
	{
		ret = slim_false;
	}

	iself = slim_handle_lock(self);
 	iself->fBookmarkManager = in_bookmarkmanager;

	slim_handle_unlock(self);
#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

void EBLBookmarkCategoryManager_initialize(hEBLBookmarkManager* self,
										   hEBL ebl)
{
	sEBLBookmarkManager* iself;
	slim_int			i;
	sEBL*				iebl;
	slim_bool			ret;
	slim_int			retInt;
	sEBLCategory*		iCategories;
	slim_int			arraylength = 0;

	iebl = slim_handle_lock(ebl);
	*self = slim_handle_alloc(sizeof(sEBLBookmarkManager));

	if (*self)
	{
		iself = slim_handle_lock(*self);
		iself->fCurrentCategory = 0;
		iself->fCategoriesReserved = 0;
		iself->fCategoryFileID = 0;
		iself->fCurrentNumberCategories = EBL_C_BOOKMARK_MAX_CATEGORIES_DEFAULT;

		/* Create dynamic array with default size */
		arraylength = sizeof(sEBLCategory) * iself->fCurrentNumberCategories;
		iself->fCategories = slim_handle_alloc(arraylength);

		if (iself->fCategories)
		{
			iCategories = slim_handle_lock(iself->fCategories);
			slim_memset(iCategories, 0, arraylength);
			iself->fMaxNumberOfBookmarks = 0;
			iself->fCurrentNumberOfBookmarks = 0;

			/* Initialize current bookmark for each bookmarklist and each list for
			   itself */

			for (i = 0; i < iself->fCurrentNumberCategories; i++)
			{

				EBLList_initialize(&iCategories[i].fBookmarks, sizeof(hEBLBookmark));
				iCategories[i].fCurrentBookmark = 0;
				iCategories[i].fID = -1;		
				iCategories[i].fName = 0;
				iCategories[i].fCustomValueOne = 0;
				iCategories[i].fCustomValueTwo = 0;
			}

			ret = EBLBookmarkCategoryManager_Register_BookmarkManager(*self, ebl);

#ifdef EBL_USE_SECUREFILE_MANAGER
			/* Register securefilemanager also by bookmarkmanager */
		iself->fSecureFileManager = iebl->fSecureFileManager;
#endif

			retInt = EBLBookmarkCategoryManager_addCategory(ebl, (slim_char*)"Default",
															0, 0);
			slim_handle_unlock(iself->fCategories);
		}

		slim_handle_unlock(*self);
	}

	slim_handle_unlock(ebl);
}

slim_bool EBLBookmarkCategoryManager_finalize(hEBLBookmarkManager self)
{
	slim_bool			ret = slim_true;
	sEBLBookmarkManager* iself;
	sEBLCategory*		iCategories;
	slim_int			i = 0;
	hEBLBookmark			bmItem;
	
	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);

	/* First free all registered bookmarks */
	for (i = 0; i < iself->fCurrentNumberCategories; i++)
	{
		while (EBLList_isEmpty(&iCategories[i].fBookmarks)== slim_false)
		{
			EBLList_getItem(&iCategories[i].fBookmarks,
						EBLList_first(&iCategories[i].fBookmarks),
						&bmItem);
			EBL_BOOKMARK_ITEM_FREE(bmItem);

			EBLList_remove(&iCategories[i].fBookmarks,
						   EBLList_first(&iCategories[i].fBookmarks));
		}

		/* Free list */
		EBLList_finalize(&iCategories[i].fBookmarks);

		if (iCategories[i].fName)
		{
			TString_Delete(iCategories[i].fName);
		}
	}
  
	/* Finally free bookmarkmanager for itself */
	slim_handle_unlock(iself->fCategories);
	slim_handle_free(iself->fCategories);
	slim_handle_unlock(self);
	slim_handle_free(self);

	return ret;
}

slim_bool EBLBookmarkManager_setMaxBookmarks(hEBLBookmarkManager self,
											 slim_int in_maxNumber)
{
	slim_bool				ret = slim_false;
	sEBLBookmarkManager*	iself;

	iself = slim_handle_lock(self);

	if (EBLBookmarkCategoryManager_countAllBookmarks
		(self) < in_maxNumber)
	{
		iself->fMaxNumberOfBookmarks = in_maxNumber;
		ret = slim_true;
	}

	slim_handle_unlock(self);
	return ret;
}

slim_int EBLBookmarkCategoryManager_WriteTLVText
		 (slim_int in_filehandle, slim_int in_tag, TString tStr,
		 slim_int* in_iWritten, slim_int* inout_checksum)
{
	slim_int retval = -1;

#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_int		alignedLen
					= calculateAlignedBufferLen(TString_Length(tStr));
	slim_handle		textHandle;
	slim_char*		text;

	/* Write tag for kind of text */
	retval = EBLSecureFileManager_saveInt(in_filehandle, in_tag,
										  in_iWritten, -1, inout_checksum);
	
	if (retval == EBL_BF_SECURE_FILE_OK)
	{
		/* Write length of text */
		retval = EBLSecureFileManager_saveInt(in_filehandle,
											  TString_Length(tStr),
				 							  in_iWritten,-1, inout_checksum);
	}

	if (retval == EBL_BF_SECURE_FILE_OK)
	{
		/* Write text */
		textHandle = slim_handle_alloc(alignedLen);

		if (textHandle)
		{
			text = slim_handle_lock(textHandle);
			slim_memset(text, 0, alignedLen);
			slim_memcpy(text, TString_Lock(tStr), TString_Length(tStr));

			retval = EBLSecureFileManager_saveBuf(in_filehandle, alignedLen,
				 								  text, in_iWritten,
												  -1, inout_checksum);
			TString_Unlock(tStr);
			slim_handle_unlock(textHandle);
			slim_handle_free(textHandle);
		}
	}

#endif

	return retval;
}

slim_int EBLBookmarkCategoryManager_WriteTLVInt
		 (slim_int in_filehandle, slim_int in_tag, slim_int in_int,
		 slim_int *in_iWritten, slim_int* inout_checksum)
{
	slim_int retval = -1;

#ifdef EBL_USE_SECUREFILE_MANAGER

	retval = EBLSecureFileManager_saveInt(in_filehandle, in_tag, in_iWritten,
										  -1, inout_checksum);

	if (retval == EBL_BF_SECURE_FILE_OK)
	{		
		/* Write length of int, always 4 bytes */
		retval = EBLSecureFileManager_saveInt(in_filehandle, sizeof(slim_int),
				 							  in_iWritten, -1, inout_checksum);

		/* Write int for itself */
		retval = EBLSecureFileManager_saveInt(in_filehandle, in_int,
											  in_iWritten, -1, inout_checksum);
	}

#endif

	return retval;
}

slim_int EBLBookmarkCategoryManager_searchTAG(hEBLBookmarkManager self,
		 slim_int filehandle, slim_int TAG, slim_int* checksum)
{
	slim_int retval = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_int intValue = 0;
	
	retval  = EBL_BF_SECURE_FILE_OK;
	while (((intValue & TAG) == 0) && (retval == EBL_BF_SECURE_FILE_OK))
	{
		retval = EBLSecureFileManager_loadInt(filehandle, &intValue, checksum);
	}

	if (retval == EBL_BF_SECURE_FILE_OK)
	{
		retval = intValue;
	}

#endif

	return retval;
}

void EBLBookmarkCategoryManager_getStringAndLength
	 (TString tStr, slim_char* out_str, slim_int* out_strLen)
{
	slim_int tmpLength = 0;
	slim_char *tmpStr = slim_nil;

	if (out_strLen != slim_nil)
	{	
		if (tStr)
		{
			tmpLength = TString_Length(tStr);
			tmpStr = TString_Lock(tStr);
	
			/* memory yet allocated and length > 0 ? */	
			if ((out_str) && (*out_strLen > 0))
			{
				slim_memcpy(out_str, tmpStr, tmpLength);
				out_str[tmpLength] = 0;
			}
			TString_Unlock(tStr);
			*out_strLen = tmpLength + 1;
		}
	}
}

#ifdef STB_PATCHES_103
/* Add on february the 24th of 2009, didn't exist before in this file */
slim_int EBLBookmarkManager_countBookmarks
		 (hEBLBookmarkManager self, slim_int in_category)
{
	slim_int retval = 0;
	sEBLBookmarkManager* iself;
	sEBLCategory*		iCategories;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);
	retval = EBLList_length(&iCategories[in_category].fBookmarks);
	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);

	return retval;
}
#endif


