/*
	eblbookmarkmanager.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblbookmarkmanager.h
*	\brief EBLBookmarkManager.h
*/

#ifndef EBL_BOOKMARKMANAGER_H
#define EBL_BOOKMARKMANAGER_H

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include <ebl.h>
#include <eblprivate.h>

#define	EBL_C_BOOKMARK_FILE_VALID			0x0005
#define	EBL_C_BOOKMARK_FILE_CORRUPT			0x0006

#define EBL_C_BOOKMARK_EXPAND_CATEGORIES	5

#define EBL_BOOKMARK_ITEM_FREE(item)	do{\
	{\
		sEBLBookmark*		iItem;\
		iItem = slim_handle_lock(item);\
		if(iItem->fURL)\
			TString_Delete((iItem)->fURL);\
		if(iItem->fTitle)\
			TString_Delete((iItem)->fTitle);\
		if(iItem->fDescription)\
			TString_Delete((iItem)->fDescription);\
		if(iItem->fCustomValueOne)\
			TString_Delete((iItem)->fCustomValueOne);\
		if(iItem->fCustomValueTwo)\
			TString_Delete((iItem)->fCustomValueTwo);\
		if(iItem->fCustomValueThree)\
			TString_Delete((iItem)->fCustomValueThree);\
		slim_handle_unlock(item);\
		slim_handle_free(item);\
	}\
}while(0)

typedef enum EBLBookmarkTags
{
	EBL_E_BOOKMARK_BEGIN_TAG = 1,
	EBL_E_BOOKMARK_URL_TAG = 2,
	EBL_E_BOOKMARK_TITLE_TAG = 3,
	EBL_E_BOOKMARK_DESCRIPTION_TAG = 4,
	EBL_E_BOOKMARK_CATEGORY_TAG = 5,
	EBL_E_BOOKMARK_CUSTOM_VALUE_ONE_TAG = 6,
	EBL_E_BOOKMARK_CUSTOM_VALUE_TWO_TAG = 7,
	EBL_E_BOOKMARK_CUSTOM_VALUE_THREE_TAG = 8,
#ifdef STB_PATCHES_131
        /*Some compilers will issue a warning here otherwise*/
	EBL_E_BOOKMARK_CHECKSUM_TAG = SLIM_INT_MAX
#else
	EBL_E_BOOKMARK_CHECKSUM_TAG = 0xffffffff
#endif

} EBL_E_BOOKMARKS_TAGS;

typedef enum EBLCategoryTags
{
	EBL_E_CATEGORY_BEGIN_TAG = 1,
	EBL_E_CATEGORY_ID_TAG = 2,
	EBL_E_CATEGORY_NAME_TAG = 3,
	EBL_E_CATEGORY_CUSTOM_ONE_TAG = 4,
	EBL_E_CATEGORY_CUSTOM_TWO_TAG = 5,
#ifdef STB_PATCHES_131
        /*Some compilers will issue a warning here otherwise*/
	EBL_E_CATEGORY_CHECKSUM_TAG = SLIM_INT_MAX
#else
	EBL_E_CATEGORY_CHECKSUM_TAG = 0xffffffff
#endif

} EBL_E_CATEGORY_TAGS;

struct sEBLCategory_
{
	EBLList					fBookmarks;
	slim_pix	fCurrentBookmark;
	slim_int    fID;
	TString		fName;
	slim_int	fCustomValueOne;
	slim_int	fCustomValueTwo;
};

typedef struct sEBLCategory_ sEBLCategory;

struct sEBLBookmarkManager_
{
	slim_handle				fCategories;
	slim_int				fCategoryFileID;
	slim_int				fCurrentCategory;
	slim_int				fCategoriesReserved;

#ifdef EBL_USE_SECUREFILE_MANAGER
	hEBLSecureFileManager	fSecureFileManager;
#endif

	slim_int				fMaxNumberOfBookmarks;
	slim_int				fCurrentNumberOfBookmarks;
	slim_int				fMaxNumberOfHistoryItems;
	slim_int				fCurrentNumberOfHistoryItems;
	slim_int				fCurrentNumberCategories;
};

typedef struct sEBLBookmarkManager_ sEBLBookmarkManager;

struct sEBLBookmark_
{
	TString		fURL;
	TString		fTitle;
	TString		fDescription;
	TString		fCustomValueOne;
	TString		fCustomValueTwo;
	TString		fCustomValueThree;
	slim_int	fCategory;
};

typedef struct sEBLBookmark_ sEBLBookmark;

void EBLBookmarkCategoryManager_initialize(hEBLBookmarkManager* self,
										    hEBL EBL);

slim_bool EBLBookmarkManagerCategory_Register_BookmarkManager
		  (hEBLBookmarkManager in_bookmarkmanager, hEBL self);

slim_bool EBLBookmarkManager_setMaxBookmarks(hEBLBookmarkManager self,
											 slim_int in_maxNumber);

void EBLBookmarkCategoryManager_SetBookmarkCategoryPath
(hEBLBookmarkManager self, slim_char* in_filename);

slim_bool EBLBookmarkCategoryManager_finalize(hEBLBookmarkManager self);

void EBLBookmarkCategoryManager_getStringAndLength(TString tStr,
												   slim_char* out_str,
												   slim_int* out_strLen);

slim_int EBLBookmarkCategoryManager_addBookmark
		 (hEBLBookmarkManager self, slim_char* in_url, slim_char* in_title,
		 slim_char* in_description, slim_int category,
		 slim_char* in_customValueOne, slim_char* in_customValueTwo,
		 slim_char* in_customValueThree, slim_bool append);

slim_bool EBLBookmarkCategoryManager_updateBookmark
		  (hEBLBookmarkManager self, slim_int* in_out_id, slim_char* in_url,
		  slim_char* in_title, slim_char* in_description, slim_int in_category,
		  slim_int in_categoryOld, slim_char* in_customValueOne,
		  slim_char* in_customValueTwo, slim_char* in_customValueThree);

slim_bool EBLBookmarkCategoryManager_deleteBookmark
		  (hEBLBookmarkManager self,	slim_int in_id, slim_int in_category);

void EBLBookmarkCategoryManager_deleteAllBookmarksOfCategory
	 (hEBLBookmarkManager self, slim_int in_category);

void EBLBookmarkCategory_getContentOfBookmark
	 (hEBLBookmarkManager self, slim_pix bookmarkPix, slim_char *out_url,
	 slim_int *in_out_urlLen, slim_char *out_title, slim_int* in_out_titleLen,
	 slim_char* out_description, slim_int* in_out_descriptionLen,
	 slim_int in_category, slim_char* in_out_customValueOne,
	 slim_int* in_out_customValueOneLength, slim_char* in_out_customValueTwo,
	 slim_int* in_out_customValueTwoLength, slim_char* in_out_customValueThree,
	 slim_int* in_out_customValueThreeLength);

slim_int EBLBookmarkCategoryManager_getFirstBookmark
		 (hEBLBookmarkManager self, slim_char *out_url, slim_int* in_out_urlLen,
		 slim_char* out_title, slim_int* in_out_titleLen,
		 slim_char* out_description, slim_int* in_out_descriptionLen,
		 slim_int in_category, slim_char* in_out_customValueOne,
		 slim_int* in_out_customValueOneLength,
		 slim_char* in_out_customValueTwo,
		 slim_int* in_out_customValueTwoLength,
		 slim_char* in_out_customValueThree,
		 slim_int* in_out_customValueThreeLength);

slim_int EBLBookmarkCategoryManager_getNextBookmark
		 (hEBLBookmarkManager self, slim_char *out_url, slim_int* in_out_urlLen,
		  slim_char* out_title, slim_int* out_titlelen,
		  slim_char* out_description, slim_int* in_out_descriptionLen,
		  slim_int in_category, slim_char* in_out_customValueOne,
		  slim_int* in_out_customValueOneLength,
		  slim_char* in_out_customValueTwo,
		  slim_int* in_out_customValueTwoLength,
		  slim_char* in_customValueThree,
		  slim_int* in_out_customValueThreeLength);

slim_int EBLBookmarkCategoryManager_getNthBookmark
		 (hEBLBookmarkManager self, slim_int in_id, slim_char *out_url,
		 slim_int *in_out_urlLen, slim_char *out_title,
		 slim_int* in_out_titleLen, slim_char* out_description,
		 slim_int* in_out_descriptionLen, slim_int in_category,
		 slim_char* out_customValueOne, slim_int* in_out_customValueOneLen,
		 slim_char* out_customValueTwo, slim_int* in_out_customValueTwoLen,
		 slim_char* out_customValueThree, slim_int* in_out_customValueThreeLen);

slim_int EBLBookmarkCategoryManager_getBookmarkIndex
		 (hEBLBookmarkManager self, slim_int in_pix, slim_int in_category);

slim_int EBLBookmarkCategoryManager_getBookmarkPixByIndex
		 (hEBLBookmarkManager self, slim_int in_index, slim_int in_category);

slim_int EBLBookmarkCategoryManager_SerializeAndWriteBookmarks
		 (hEBLBookmark self, slim_int in_filehandle, slim_int* in_iWritten,
		 slim_int* inout_checksum);

slim_int EBLBookmarkCategoryManager_SerializeAndWriteCategories
		 (hEBLCategory self, slim_int in_filehandle, slim_int* in_iWritten,
		 slim_int* inout_checksum);

slim_int EBLBookmarkCategoryManager_ReadAndDeserializeBookmarks
		 (hEBLBookmarkManager self, slim_int filehandle , slim_int *checksum);

slim_int EBLBookmarkCategoryManager_ReadAndDeserializeCategories
		 (hEBLBookmarkManager self, slim_int filehandle , slim_int *checksum);

slim_int EBLBookmarkManager_countBookmarks
		 (hEBLBookmarkManager self, slim_int in_category);

slim_int EBLBookmarkCategoryManager_countAllBookmarks
		 (hEBLBookmarkManager self);

slim_int EBLBookmarkCategoryManager_SaveFiles
		 (hEBLBookmarkManager self, slim_int in_category);

slim_int EBLBookmarkCategoryManager_LoadFiles
		 (hEBLBookmarkManager self);

slim_int EBLBookmarkCategoryManager_getBookmarkIfExists
		 (hEBLBookmarkManager self, slim_char* in_url, slim_int* out_category);

/*
 *	Functions for category management
 */

slim_int EBLBookmarkCategoryManager_getFirstCategory
		 (hEBLBookmarkManager self, slim_char* out_categoryName,
		 slim_int* in_out_categoryNameLength,
		 slim_int* out_customValueOne, slim_int* out_customValueTwo);

slim_int EBLBookmarkCategoryManager_getNextCategory
		 (hEBLBookmarkManager self, hEBL ebl, slim_char* in_out_categoryName,
		 slim_int* in_out_categoryNameLength, slim_int* out_customValueOne,
		 slim_int* out_customValueTwo);

slim_int EBLBookmarkCategoryManager_addCategory
		 (hEBL self, slim_char* in_categoryName,
		 slim_int in_customValueOne, slim_int in_customValueTwo);

slim_int EBLBookmarkManager_getNextFreeCategory
		 (hEBLBookmarkManager self);

slim_bool EBLBookmarkCategoryManager_updateCategory
		 (hEBLBookmarkManager self, slim_int in_id, slim_char* in_categoryName,
		 slim_int in_customValueOne, slim_int in_customValueTwo);

slim_bool EBLBookmarkCategoryManager_deleteCategory
		  (hEBLBookmarkManager self, slim_int in_categoryID, slim_int move);

slim_int EBLBookmarkCategoryManager_getNumCategories
		 (hEBLBookmarkManager self);

slim_int EBLBookmarkCategoryManager_getCountBookmarksInCategory
		 (hEBLBookmarkManager self, slim_int in_category);

slim_int EBLBookmarkCategoryManager_countAllBookmarks
		 (hEBLBookmarkManager self);

slim_int EBLBookmarkCategoryManager_serializeAndWriteCategory
		 (sEBLCategory iself, slim_int in_filehandle, slim_int* inout_iWritten,
		  slim_int* inout_checksum);

slim_int EBLBookmarkCategoryManager_SaveCategories
		 (hEBLBookmarkManager self);


slim_int EBLBookmarkCategoryManager_WriteTLVText
		 (slim_int in_filehandle, slim_int in_tag, TString tStr,
		 slim_int* in_iWritten, slim_int* inout_checksum);

slim_int EBLBookmarkCategoryManager_WriteTLVInt
		 (slim_int in_filehandle, slim_int in_tag, slim_int in_int,
		 slim_int *in_iWritten, slim_int* inout_checksum);

slim_int EBLBookmarkCategoryManager_searchTAG
		 (hEBLBookmarkManager self, slim_int filehandle, slim_int in_tag,
		 slim_int* checksum);

slim_int EBLBookmarkCategoryManager_LoadCategories
		 (hEBLBookmarkManager self);


#endif
