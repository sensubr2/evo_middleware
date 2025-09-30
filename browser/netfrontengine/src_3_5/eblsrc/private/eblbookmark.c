/*
	eblbookmark.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/



#include <slim/libcore.h>
#include "ebl.h"
#include "eblprivate.h"
#include "eblbookmarkmanager.h"
#include "eblsecurefilemanager.h"

void EBLBookmarkCategoryManager_SetBookmarkCategoryPath(hEBL self, 
														slim_char* in_filename)
{
#ifdef EBL_USE_SECUREFILE_MANAGER

	sEBL					*iself;
	sEBLBookmarkManager		*ibookmarks;
	sEBLCategory			*iCategories;
	slim_int			i;
	slim_handle			tmpFilenameHandle;
	slim_char*			tmpFilename = slim_nil;
	slim_int			tmpFilenameLength = 0;
	slim_char			countStr[12];
	slim_int			countStrRes;
	slim_int			filenameLength = 0;
	slim_bool			retBool;

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);
	
	if (in_filename)
	{
		filenameLength = slim_strlen(in_filename);

		/* Add category file to securefilemanager list */
		tmpFilenameLength = filenameLength + 6; /* "index" + NT */
		tmpFilenameHandle = slim_handle_alloc(tmpFilenameLength + 1);

		if (tmpFilenameHandle)
		{
			tmpFilename = slim_handle_lock(tmpFilenameHandle);
			slim_strcpy(tmpFilename, in_filename);
			slim_strcat(tmpFilename, (slim_char*)"index_");

			ibookmarks->fCategoryFileID
								= EBLSecureFileManager_AddFileToSecurefilemanager
						 		  (iself->fSecureFileManager, tmpFilename,
								  tmpFilenameLength);

			slim_handle_unlock(tmpFilenameHandle);
			slim_handle_free(tmpFilenameHandle);
			tmpFilename = slim_nil;
		
 			/* Load categories */
			EBLBookmarkCategoryManager_LoadCategories(self);

			/* Turn files to avoid that only one file is used when bookmarks
				are only written once per session	*/
			EBLSecureFileManager_turnFile(iself->fSecureFileManager,
										  ibookmarks->fCategoryFileID);

			iCategories = slim_handle_lock(ibookmarks->fCategories);

			/* Add all bookmark files to securefilemanager list */
			for (i = 0; i < ibookmarks->fCurrentNumberCategories; i++)
			{
				countStrRes = slim_format_int(countStr, i);
				countStr[countStrRes] = 0;

				/* +3 -> "C" + "_" + NT */
				tmpFilenameLength = filenameLength + countStrRes + 3;
				tmpFilenameHandle = slim_handle_alloc(tmpFilenameLength);

				if (tmpFilenameHandle)
				{
					tmpFilename = slim_handle_lock(tmpFilenameHandle);
					slim_strcpy(tmpFilename, in_filename);
					slim_strcat(tmpFilename, (slim_char*)"C");
					slim_strcat(tmpFilename, countStr);
					slim_strcat(tmpFilename, (slim_char*)"_");
					
					iCategories[i].fID =
							EBLSecureFileManager_AddFileToSecurefilemanager
							(iself->fSecureFileManager, tmpFilename, tmpFilenameLength);

					slim_handle_unlock(tmpFilenameHandle);
					slim_handle_free(tmpFilenameHandle);
				}
			}
			slim_handle_unlock(ibookmarks->fCategories);

			/* Load bookmarks */
			EBLBookmarkCategoryManager_LoadFiles(self);
		}
	}
	else
	{
		/* remove bookmark and category files from securefile manager */
		retBool = EBLSecureFileManager_RemoveFileFromSecurefilemanager
				  (iself->fSecureFileManager, ibookmarks->fCategoryFileID);
	}

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);	

#endif	
}


slim_int EBLBookmarkCategoryManager_WriteLengthOfBookmark(
sEBLBookmark *iself, slim_int in_filehandle, slim_int* in_iWritten,
slim_int* inout_checksum)
{
	slim_int	ret = -1;

#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_int bookmarkLength = 0;

	/* length of URL */
	bookmarkLength = calculateAlignedBufferLen(TString_Length(iself->fURL)) +
					 2 * sizeof(slim_int);
	
	/* length of title if exists */
	if (iself->fTitle)
	{
		bookmarkLength += calculateAlignedBufferLen
						  (TString_Length(iself->fTitle)) +
						  2 * sizeof(slim_int);
	}
	/* length of category */
	bookmarkLength += 3 * sizeof(slim_int);
	/* length of description */
	if (iself->fDescription)
	{
		bookmarkLength += calculateAlignedBufferLen
						  (TString_Length(iself->fDescription)) +
						  2 * sizeof(slim_int);
	}
	/* length of custom values */
	if (iself->fCustomValueOne)
	{
		bookmarkLength += calculateAlignedBufferLen
						  (TString_Length(iself->fCustomValueOne)) + 
						  2 * sizeof(slim_int);
	}

	if (iself->fCustomValueTwo)
	{
		bookmarkLength += calculateAlignedBufferLen
						  (TString_Length(iself->fCustomValueTwo)) + 
						  2 * sizeof(slim_int);
	}
	
	if (iself->fCustomValueThree)
	{
		bookmarkLength += calculateAlignedBufferLen
						  (TString_Length(iself->fCustomValueThree)) + 
						  2 * sizeof(slim_int);
	}

	ret = EBLSecureFileManager_saveInt(in_filehandle, bookmarkLength,
									   in_iWritten,	-1, inout_checksum);
#endif

	return ret;
}

slim_int EBLBookmarkCategoryManager_serializeAndWriteBookmarks
		 (hEBLBookmark self, slim_int in_filehandle, slim_int* in_iWritten,
		 slim_int* inout_checksum)
{
	
	slim_int retval = EBL_BF_SECURE_FILE_OK;

#ifdef EBL_USE_SECUREFILE_MANAGER

	sEBLBookmark *iself;

	iself = slim_handle_lock(self);
							
	/* write EBL_E_BOOKMARK_BEGIN_TAG */
	retval = EBLSecureFileManager_saveInt(in_filehandle,
										  EBL_E_BOOKMARK_BEGIN_TAG, in_iWritten,
										  -1, inout_checksum);

	if (retval == EBL_BF_SECURE_FILE_OK)
	{
		/* write length of whole bookmark */
		retval = EBLBookmarkCategoryManager_WriteLengthOfBookmark(
								iself, in_filehandle, in_iWritten,
				 				inout_checksum);
	}
	if (retval == EBL_BF_SECURE_FILE_OK)
	{		
		/* write bookmark url */
		retval = EBLBookmarkCategoryManager_WriteTLVText(
								in_filehandle, EBL_E_BOOKMARK_URL_TAG,
				 				iself->fURL, in_iWritten, inout_checksum);
	}
	if ((iself->fTitle != 0) && (retval == EBL_BF_SECURE_FILE_OK))
	{
		/* write bookmark title */
		retval = EBLBookmarkCategoryManager_WriteTLVText(
								in_filehandle, EBL_E_BOOKMARK_TITLE_TAG,
				 				iself->fTitle, in_iWritten, inout_checksum);
	}			
	if ((iself->fDescription != 0) &&  (retval == EBL_BF_SECURE_FILE_OK)) 
	{
		/* write bookmark description */
		retval = EBLBookmarkCategoryManager_WriteTLVText(
								in_filehandle, EBL_E_BOOKMARK_DESCRIPTION_TAG,
				 				iself->fDescription, in_iWritten,
								inout_checksum);		
	}

	if (retval == EBL_BF_SECURE_FILE_OK)
	{		
		/* write category of bookmark */
		retval = EBLBookmarkCategoryManager_WriteTLVInt(
								in_filehandle, EBL_E_BOOKMARK_CATEGORY_TAG,
				 				iself->fCategory, in_iWritten, inout_checksum);
	}

	if ((iself->fCustomValueOne != 0) && (retval == EBL_BF_SECURE_FILE_OK)) 
	{
		/* Write first custom value if it exists */
		retval = EBLBookmarkCategoryManager_WriteTLVText
				 (in_filehandle, EBL_E_BOOKMARK_CUSTOM_VALUE_ONE_TAG,
				  iself->fCustomValueOne, in_iWritten, inout_checksum);
	}

	if ((iself->fCustomValueTwo != 0) && (retval == EBL_BF_SECURE_FILE_OK))
	{
		/* Write second custom value if it exists */
		retval = EBLBookmarkCategoryManager_WriteTLVText
				 (in_filehandle, EBL_E_BOOKMARK_CUSTOM_VALUE_TWO_TAG,
				 iself->fCustomValueTwo, in_iWritten, inout_checksum);	
	}

	if ((iself->fCustomValueThree != 0) && (retval == EBL_BF_SECURE_FILE_OK))
	{
		/* Write first custom value if it exists */
		retval = EBLBookmarkCategoryManager_WriteTLVText
				 (in_filehandle, EBL_E_BOOKMARK_CUSTOM_VALUE_THREE_TAG,
				 iself->fCustomValueThree, in_iWritten, inout_checksum);	
	}
										
	slim_handle_unlock(self);

#endif

	return retval;	
}


slim_int EBLBookmarkCategoryManager_FillTextElement(slim_handle* out_textHandle,
													slim_int* out_textLength,
													slim_int filehandle,
													slim_int* checksum)
{
	slim_int		retval = EBL_BF_SECURE_FILE_OK;

#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_char*		bufValue;
	slim_int		intValue;
	slim_handle		textHandle;
	slim_char*		text;
	slim_int		alignedLen = 0;

	retval = EBLSecureFileManager_loadInt(filehandle, &intValue, checksum);

	if (retval == EBL_BF_SECURE_FILE_OK && intValue > 0)
	{
		*out_textLength = intValue;
		*out_textHandle = slim_handle_alloc(intValue + 1);

		retval = EBL_BF_SECURE_FILE_ERROR;

		if (*out_textHandle)
		{
			bufValue = slim_handle_lock(*out_textHandle);

			alignedLen = calculateAlignedBufferLen(intValue);
			textHandle = slim_handle_alloc(alignedLen);

			if (textHandle)
			{
				text = slim_handle_lock(textHandle);

				retval = EBLSecureFileManager_loadBuf(filehandle, alignedLen, text,
													  checksum);
				slim_memcpy(bufValue, text, intValue);
				bufValue[intValue] = 0;

				slim_handle_unlock(textHandle);
				slim_handle_free(textHandle);
			}

			slim_handle_unlock(*out_textHandle);
		}
	}

#endif
	
	return retval;
}

slim_int EBLBookmarkCategoryManager_ReadAndDeserializeBookmarks
		 (hEBL self, slim_int filehandle , slim_int *checksum)
{
	slim_int 			retval = EBL_BF_SECURE_FILE_OK;

#ifdef EBL_USE_SECUREFILE_MANAGER
	sEBL*			iself;
	sEBLBookmarkManager* ibookmarks;
	slim_int			intValue;
	slim_char*			url = slim_nil;
	slim_char*			title = slim_nil;
	slim_char*			description = slim_nil;
	slim_char*			customValueOne = slim_nil;
	slim_char*			customValueTwo = slim_nil;
	slim_char*			customValueThree = slim_nil;
	slim_int			category = 0;
	slim_int			urlLength = 0;
	slim_int			titleLength = 0;
	slim_int			descriptionLength = 0;
	slim_int			customValueOneLength = 0;
	slim_int			customValueTwoLength = 0;
	slim_int			customValueThreeLength = 0;
	slim_bool			deserializeFinished = slim_false;
	slim_int			tag;
	slim_handle			urlHandle = slim_nil;
	slim_handle			descriptionHandle = slim_nil;
	slim_handle			titleHandle = slim_nil;
	slim_handle			customValueOneHandle = slim_nil;
	slim_handle			customValueTwoHandle = slim_nil;
	slim_handle			customValueThreeHandle = slim_nil;

	slim_int allTags = EBL_E_BOOKMARK_BEGIN_TAG | EBL_E_BOOKMARK_URL_TAG |
					   EBL_E_BOOKMARK_TITLE_TAG | EBL_E_BOOKMARK_DESCRIPTION_TAG |
					   EBL_E_BOOKMARK_CATEGORY_TAG |
					   EBL_E_BOOKMARK_CUSTOM_VALUE_ONE_TAG |
					   EBL_E_BOOKMARK_CUSTOM_VALUE_TWO_TAG |
					   EBL_E_BOOKMARK_CUSTOM_VALUE_THREE_TAG |
					   EBL_BF_SECURE_FILE_CHECKSUM_TAG;

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);

	retval = EBLBookmarkCategoryManager_searchTAG(iself->fBookmarkManager,
												  filehandle,
			 									  EBL_E_BOOKMARK_BEGIN_TAG,
												  checksum);

	if (retval)
	{
		/* First read length of bookmark */
		retval = EBLSecureFileManager_loadInt(filehandle, &intValue, checksum);

		/* Read all data until an error occurs or the file ends */
		while (retval == EBL_BF_SECURE_FILE_OK &&
						 deserializeFinished == slim_false)
		{
			retval = 0;
			retval = EBLBookmarkCategoryManager_searchTAG
					 (iself->fBookmarkManager, filehandle, allTags, checksum);
			tag = retval;
			switch (tag)
			{
				case EBL_E_BOOKMARK_URL_TAG:
				{
					retval = EBLBookmarkCategoryManager_FillTextElement
							 (&urlHandle, &urlLength, filehandle, checksum);
					break;
				}
				case EBL_E_BOOKMARK_TITLE_TAG:
				{
					retval = EBLBookmarkCategoryManager_FillTextElement
							 (&titleHandle, &titleLength, filehandle, checksum);
					break;
				}
				case EBL_E_BOOKMARK_DESCRIPTION_TAG:
				{
					retval = EBLBookmarkCategoryManager_FillTextElement
							 (&descriptionHandle, &descriptionLength,
							 filehandle, checksum);
					break;
				}
				case EBL_E_BOOKMARK_CUSTOM_VALUE_ONE_TAG:
				{
					retval = EBLBookmarkCategoryManager_FillTextElement
							 (&customValueOneHandle, &customValueOneLength,
							 filehandle, checksum);
					break;
				}
				case EBL_E_BOOKMARK_CUSTOM_VALUE_TWO_TAG:
				{
					retval = EBLBookmarkCategoryManager_FillTextElement
							 (&customValueTwoHandle, &customValueTwoLength,
							 filehandle, checksum);
					break;
				}
				case EBL_E_BOOKMARK_CUSTOM_VALUE_THREE_TAG:
				{
					retval = EBLBookmarkCategoryManager_FillTextElement
							 (&customValueThreeHandle, &customValueThreeLength,
							 filehandle, checksum);
					break;
				}
				case EBL_E_BOOKMARK_CATEGORY_TAG:
				{					
					retval = EBLSecureFileManager_loadInt(filehandle,
														  &intValue, checksum);
					if (retval == EBL_BF_SECURE_FILE_OK && intValue > 0)
					{
						retval = EBLSecureFileManager_loadInt(filehandle,
															  &intValue,
															  checksum);
						category = intValue;
					}
					break;
				}
				case EBL_E_BOOKMARK_BEGIN_TAG:				
				case EBL_BF_SECURE_FILE_TIMESTAMP_TAG:
				case EBL_BF_SECURE_FILE_CHECKSUM_TAG:
				{

					if (urlHandle == slim_nil)
					{
						retval = EBL_BF_SECURE_FILE_ERROR;
					}
					else
					{
						url = slim_handle_lock(urlHandle);		

						if (titleHandle != slim_nil)
						{				
							title = slim_handle_lock(titleHandle);
						}
						if (descriptionHandle != slim_nil)
						{
							description = slim_handle_lock(descriptionHandle);
						}
						if (customValueOneHandle != slim_nil)
						{
							customValueOne = slim_handle_lock
											 (customValueOneHandle);
						}
						if (customValueTwoHandle != slim_nil)
						{
							customValueTwo = slim_handle_lock
											 (customValueTwoHandle);
						}
						if (customValueThreeHandle != slim_nil)
						{
							customValueThree = slim_handle_lock
											   (customValueThreeHandle);
						}
						
						retval = EBLBookmarkCategoryManager_addBookmark
								 (iself->fBookmarkManager, url, title,
								 description, category, customValueOne, 
								 customValueTwo, customValueThree,
								 slim_true);

						slim_handle_unlock(urlHandle);
						slim_handle_free(urlHandle);
						urlHandle = slim_nil;
						url = slim_nil;

						if (titleHandle != slim_nil)
						{
							slim_handle_unlock(titleHandle);
							slim_handle_free(titleHandle);
							titleHandle = slim_nil;
							title = slim_nil;
						}
						if (descriptionHandle != slim_nil)
						{
							slim_handle_unlock(descriptionHandle);
							slim_handle_free(descriptionHandle);
							descriptionHandle = slim_nil;
							description = slim_nil;
						}
						if (customValueOneHandle != slim_nil)
						{
							slim_handle_unlock(customValueOneHandle);
							slim_handle_free(customValueOneHandle);
							customValueOneHandle = slim_nil;
							customValueOne = slim_nil;
						}
						if (customValueTwoHandle != slim_nil)
						{
							slim_handle_unlock(customValueTwoHandle);
							slim_handle_free(customValueTwoHandle);
							customValueTwoHandle = slim_nil;
							customValueTwo = slim_nil;
						}
						if (customValueThreeHandle != slim_nil)
						{
							slim_handle_unlock(customValueThreeHandle);
							slim_handle_free(customValueThreeHandle);
							customValueThreeHandle = slim_nil;
							customValueThree = slim_nil;
						}

						if (retval && (tag == EBL_E_BOOKMARK_BEGIN_TAG))
						{							
							/* read length of next bookmark */
							retval = EBLSecureFileManager_loadInt(filehandle,
																  &intValue,
									 							  checksum);
						}
						else
						{
							deserializeFinished = slim_true;
						}		

						urlLength = 0;
						titleLength = 0;
						descriptionLength = 0;
						customValueOneLength = 0;
						customValueTwoLength = 0;	
						customValueThreeLength = 0;
						category = 0;

						retval = EBL_BF_SECURE_FILE_OK;
					}
					break;
				}
				default:
				{
					break;
				}
			}
		}
#ifdef CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15731_15736
		if (urlHandle != slim_nil) {
			slim_handle_free(urlHandle);
		}
		if (titleHandle != slim_nil) {
			slim_handle_free(titleHandle);
		}
		if (descriptionHandle != slim_nil) {
			slim_handle_free(descriptionHandle);
		}
		if (customValueOneHandle != slim_nil) {
			slim_handle_free(customValueOneHandle);
		}
		if (customValueTwoHandle != slim_nil) {
			slim_handle_free(customValueTwoHandle);
		}
		if (customValueThreeHandle != slim_nil) {
			slim_handle_free(customValueThreeHandle);
		}		
#endif /* CONFIG_USE_COVERITY_FIX_RESOURCE_LEAK_15731_15736 */
	}	
	else
	{
		retval = EBL_BF_SECURE_FILE_ERROR;
	}	

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif

	return retval;
}

slim_int EBLBookmarkCategoryManager_SaveFiles(hEBLBookmarkManager self,
											  slim_int in_category)
{
	slim_int			retval = EBL_BF_SECURE_FILE_OK;

#ifdef EBL_USE_SECUREFILE_MANAGER

	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;
	hEBLBookmark			bmItem;
	slim_int			i;
	slim_int			max;
	slim_pix			pix;	
	slim_int			filehandle = -1;
	slim_int			checksum;
	slim_int			iWritten = 0;
	slim_int			timestamp = 1;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);
		
	if (iCategories[in_category].fID >= 0)
	{
		filehandle = EBLSecureFileManager_openFile(iself->fSecureFileManager,
					 iCategories[in_category].fID,
					 SLIM_STREAM_WRITE|SLIM_STREAM_CREATE, &timestamp);

		if (filehandle != -1)
		{
			checksum = 0xffffffff;

			max = EBLList_length(&iCategories[in_category].fBookmarks);

			/* Are bookmarks available? */
			if (max > 0)
			{
				for ( i = 0; i < max; i++ )
				{
					/* Serialize bookmark data */
					pix = EBLList_nth(&iCategories[in_category].fBookmarks, i);
					EBLList_getItem(&iCategories[in_category].fBookmarks, pix,
									&bmItem);

					retval
						= EBLBookmarkCategoryManager_serializeAndWriteBookmarks
						  (bmItem, filehandle, &iWritten, &checksum);
					if (retval != EBL_BF_SECURE_FILE_OK)
					{
						break;
					}
				}		
				/* At least write timestamp and checksum for later security */
				if (retval == EBL_BF_SECURE_FILE_OK)
				{		
					/* Write timestamp */
					retval = EBLBookmarkCategoryManager_WriteTLVInt(filehandle,
							 EBL_BF_SECURE_FILE_TIMESTAMP_TAG, timestamp,
							 &iWritten, &checksum);		
				}
		
				if (retval == EBL_BF_SECURE_FILE_OK)
				{
					/* At least write checksum */
					retval = EBLBookmarkCategoryManager_WriteTLVInt(
							 filehandle, EBL_BF_SECURE_FILE_CHECKSUM_TAG,
							 checksum, &iWritten, 0);
				}
			}
			
			EBLSecureFileManager_closeFile(self, filehandle);

			/* no bookmarks available? file ist no longer required */
			if (max == 0)
			{	
				EBLSecureFileManager_deleteFile(iself->fSecureFileManager,
												slim_nil,
												iCategories[in_category].fID);
			}
		}
	}

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);	

#endif
	
	return retval;
}

slim_int EBLBookmarkCategoryManager_LoadFiles(hEBL self)
{
	slim_int			retval = EBL_BF_SECURE_FILE_OK;

#ifdef EBL_USE_SECUREFILE_MANAGER
	sEBL*			iself;
	sEBLBookmarkManager* ibookmarks;
	sEBLCategory*		iCategories;
	slim_int			checksum;
	slim_int			filehandle = -1;
	slim_int			i = 0;

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);
	iCategories = slim_handle_lock(ibookmarks->fCategories);

	for (i = 0; i < ibookmarks->fCurrentNumberCategories; i++)
	{
		if (iCategories[i].fID >= 0)
		{
			filehandle = EBLSecureFileManager_openFile(iself->fSecureFileManager,
						 iCategories[i].fID, SLIM_STREAM_READ, slim_nil);

			if (filehandle != -1)
			{		
				checksum  = 0xffffffff;
				retval = EBLBookmarkCategoryManager_ReadAndDeserializeBookmarks
						 (self, filehandle, &checksum);

				EBLSecureFileManager_closeFile(self, filehandle);
			}
		
			/* Turn files to avoid that only one file is used when bookmarks
			   are only written once per session	*/
			EBLSecureFileManager_turnFile(iself->fSecureFileManager,
										  iCategories[i].fID);
		}
	}

	slim_handle_unlock(ibookmarks->fCategories);
	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif

	return retval;
}


slim_int EBLBookmarkCategoryManager_addBookmark(hEBLBookmarkManager self,
slim_char* in_url, slim_char* in_title, slim_char* in_description,
slim_int in_category, slim_char* in_customValueOne,
slim_char* in_customValueTwo, slim_char* in_customValueThree,
slim_bool append)
{
    slim_int			ret = -1;
    hEBLBookmark			newBM;
    sEBLBookmark* 		newBMI;
	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;		
	slim_pix			ret_pix;
	
	iself = slim_handle_lock(self);

	if ((iself->fMaxNumberOfBookmarks == 0) ||
		(iself->fCurrentNumberOfBookmarks < iself->fMaxNumberOfBookmarks))
	{
		iCategories = slim_handle_lock(iself->fCategories);

		/* Create new bookmark item and fill it with data */
		newBM = slim_handle_alloc(sizeof(sEBLBookmark));

		if (newBM)
		{
			newBMI = slim_handle_lock(newBM);
		
			newBMI->fURL = 0;
			newBMI->fTitle = 0;
			newBMI->fDescription = 0;
			newBMI->fCustomValueOne = 0;
			newBMI->fCustomValueTwo = 0;
			newBMI->fCustomValueThree = 0;
			newBMI->fCategory = in_category;
				
			if (in_url != 0)
			{
				newBMI->fURL = String_NewSS(in_url, slim_strlen(in_url));
			}
			if (in_title !=0)
			{
				newBMI->fTitle = String_NewSS(in_title, slim_strlen(in_title));
			}
			if (in_description != 0)
			{
				newBMI->fDescription = String_NewSS(in_description,
													slim_strlen(in_description));
			}
			if (in_customValueOne != 0)
			{
				newBMI->fCustomValueOne = String_NewSS(in_customValueOne,
													   slim_strlen
													   (in_customValueOne));
			}
			if (in_customValueTwo != 0)
			{
				newBMI->fCustomValueTwo = String_NewSS(in_customValueTwo,
													   slim_strlen
													   (in_customValueTwo));
			}
			if (in_customValueThree != 0)
			{
				newBMI->fCustomValueThree = String_NewSS(in_customValueThree,
				slim_strlen(in_customValueThree));
			}
		
			slim_handle_unlock(newBM);
			
			/* push new item into the bookmarklist */
			if (append == slim_true)
			{
				ret_pix = EBLList_append(&iCategories[in_category].fBookmarks,
										 &newBM );
			}
			else
			{
				ret_pix = EBLList_prepend(&iCategories[in_category].fBookmarks,
										  &newBM );
			}
				
			/* return pix, return -1 if an error occured */
			if ((slim_int)ret_pix > 0)
			{
				ret = (slim_int)ret_pix;
				iself->fCurrentNumberOfBookmarks++;
			}
		}
		slim_handle_unlock(iself->fCategories);
	}

	slim_handle_unlock(self);
    return ret;
}

slim_bool EBLBookmarkCategoryManager_updateBookmark(hEBLBookmarkManager self,
slim_int* in_out_id, slim_char* in_url, slim_char* in_title,
slim_char* in_description, slim_int in_category, slim_int in_categoryOld,
slim_char* in_customValueOne, slim_char* in_customValueTwo,
slim_char* in_customValueThree)
{

	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;
	hEBLBookmark			bookmark = 0;
	sEBLBookmark*		ibookmark;
	slim_bool			ret = slim_false;

	iself = slim_handle_lock(self);

	iCategories = slim_handle_lock(iself->fCategories);

	if (in_categoryOld >= 0)
	{
		if (EBLList_order(&iCategories[in_categoryOld].fBookmarks,
						  (slim_pix)*in_out_id) > -1)
		{
			EBLList_getItem(&iCategories[in_categoryOld].fBookmarks,
							(slim_pix) *in_out_id, &bookmark);	
				if (bookmark != 0)
			{
				ibookmark = slim_handle_lock(bookmark);
		
				if (in_url != slim_nil)
				{
					if (ibookmark->fURL)
					{
						TString_Delete(ibookmark->fURL);
					}
					ibookmark->fURL = String_NewSS(in_url, slim_strlen(in_url));
				}
				if (in_title != slim_nil)
				{
					if (ibookmark->fTitle)
					{
						TString_Delete(ibookmark->fTitle);
					}
					ibookmark->fTitle = String_NewSS(in_title,
													 slim_strlen(in_title));
				}
				if (in_description != slim_nil)
				{
					if (ibookmark->fDescription)
					{
						TString_Delete(ibookmark->fDescription);
					}
					ibookmark->fDescription = String_NewSS(in_description,
											slim_strlen(in_description));
				}
				if (in_customValueOne != slim_nil)
				{
					if (ibookmark->fCustomValueOne)
					{
						TString_Delete(ibookmark->fCustomValueOne);
					}
					ibookmark->fCustomValueOne = String_NewSS(in_customValueOne,
											slim_strlen(in_customValueOne));
				}
				if (in_customValueTwo != slim_nil)
				{
					if (ibookmark->fCustomValueTwo)
					{
						TString_Delete(ibookmark->fCustomValueTwo);
					}
					ibookmark->fCustomValueTwo = String_NewSS(in_customValueTwo,
											slim_strlen(in_customValueTwo));
				}
				if (in_customValueThree != slim_nil)
				{
					if (ibookmark->fCustomValueThree)
					{
						TString_Delete(ibookmark->fCustomValueThree);
					}
					ibookmark->fCustomValueThree
						= String_NewSS(in_customValueThree,
									   slim_strlen(in_customValueThree));
				}
		
				if (in_category < iself->fCurrentNumberCategories)
				{
					if (iCategories[in_category].fName)
					{
						ibookmark->fCategory = in_category;
					}
				}
				slim_handle_unlock(bookmark);
				
		
				/* Delete bookmark from old category list and append to new
				   category list*/
				if (in_category != in_categoryOld &&
					in_category < iself->fCurrentNumberCategories)
				{
					/* check if category is applied */
					if (iCategories[in_category].fName)
					{	
						EBLList_remove(&iCategories[in_categoryOld].fBookmarks,
									(slim_pix)*in_out_id);
						*in_out_id
							= (slim_int)EBLList_append
										(&iCategories[in_category].fBookmarks,
										 &bookmark);

						if (*in_out_id == 0)
						{
							iself->fCurrentNumberOfBookmarks--;
						}
		
	#ifdef EBL_USE_SECUREFILE_MANAGER
						/* Save old bookmark list*/
						EBLBookmarkCategoryManager_SaveFiles(self,
															 in_categoryOld);
	#endif
					}
				}
			
	#ifdef EBL_USE_SECUREFILE_MANAGER
				/* Save new bookmark list */
				EBLBookmarkCategoryManager_SaveFiles(self, in_category);
	#endif
				ret = slim_true;
			}
		}
	}

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);

	return ret;
}

slim_bool EBLBookmarkCategoryManager_deleteBookmark(hEBLBookmarkManager self,
													slim_int in_id,
													slim_int in_category)
{
	sEBLBookmarkManager* iself;
	sEBLCategory*		iCategories;
	slim_bool			ret = slim_false;
	hEBLBookmark			bmItem;

    iself = slim_handle_lock(self);

	if (in_id)
	{
		if (in_category < iself->fCurrentNumberCategories)
		{	
			iCategories = slim_handle_lock(iself->fCategories);

			if ((iCategories[in_category].fName) && (in_id != 0)
				 && EBLList_order(&iCategories[in_category].fBookmarks,
				 (slim_pix)in_id) > -1)
			{
				EBLList_getItem(&iCategories[in_category].fBookmarks,
						(slim_pix)in_id,
						&bmItem);
				EBL_BOOKMARK_ITEM_FREE(bmItem);
			
				EBLList_remove(&iCategories[in_category].fBookmarks,
							   (slim_pix)in_id);
				if (iself->fCurrentNumberOfBookmarks > 0)
				{
					iself->fCurrentNumberOfBookmarks--;
				}
				ret = slim_true;
			}

			slim_handle_unlock(iself->fCategories);
		}
	}
    slim_handle_unlock(self);

	return ret;
}

void EBLBookmarkCategoryManager_deleteAllBookmarksOfCategory
	 (hEBLBookmarkManager self, slim_int in_category)
{
    sEBLBookmarkManager* iself;
	sEBLCategory*		iCategories;
	hEBLBookmark			bmItem;

    iself = slim_handle_lock(self);	
	iCategories = slim_handle_lock(iself->fCategories);

	while (EBLList_isEmpty(&iCategories[in_category].fBookmarks)== slim_false)
	{
		EBLList_getItem(&iCategories[in_category].fBookmarks,
						EBLList_first(&iCategories[in_category].fBookmarks),
						&bmItem);
		EBL_BOOKMARK_ITEM_FREE(bmItem);
			
		EBLList_remove(&iCategories[in_category].fBookmarks,
					   EBLList_first(&iCategories[in_category].fBookmarks));
		if (iself->fCurrentNumberOfBookmarks > 0)
		{
			iself->fCurrentNumberOfBookmarks--;
		}
	}

#ifdef EBL_USE_SECUREFILE_MANAGER
	EBLBookmarkCategoryManager_SaveFiles(self, in_category);
#endif

	slim_handle_unlock(iself->fCategories);
    slim_handle_unlock(self);
}


void EBLBookmarkCategory_getContentOfBookmark
	 (hEBLBookmarkManager self, slim_pix bookmarkPix, slim_char *out_url,
	 slim_int *in_out_urlLen, slim_char *out_title, slim_int* in_out_titleLen,
	 slim_char* out_description, slim_int* in_out_descriptionLen,
	 slim_int in_category, slim_char* out_customValueOne,
	 slim_int* in_out_customValueOneLen, slim_char* out_customValueTwo,
	 slim_int* in_out_customValueTwoLen, slim_char* out_customValueThree,
	 slim_int* in_out_customValueThreeLen)
{	
	sEBLBookmarkManager	*iself;
	hEBLBookmark			bookmark;
	sEBLBookmark*		ibookmark;
	sEBLCategory*		iCategories;

	iself = slim_handle_lock(self);

	if (bookmarkPix != 0)
	{
		iCategories = slim_handle_lock(iself->fCategories);

		EBLList_getItem(&iCategories[in_category].fBookmarks, bookmarkPix,
						&bookmark);
		
		ibookmark = slim_handle_lock(bookmark);

		/* get URL */
		EBLBookmarkCategoryManager_getStringAndLength(
									ibookmark->fURL, out_url, in_out_urlLen);
		/* get title */
		EBLBookmarkCategoryManager_getStringAndLength
								   (ibookmark->fTitle, out_title,
									in_out_titleLen);
		/* get description */
		EBLBookmarkCategoryManager_getStringAndLength
								   (ibookmark->fDescription, out_description,
					   				in_out_descriptionLen);
		/* get first custom value */
		EBLBookmarkCategoryManager_getStringAndLength
								   (ibookmark->fCustomValueOne,
								    out_customValueOne,
						   			in_out_customValueOneLen);

		/* get second custom value */
		EBLBookmarkCategoryManager_getStringAndLength
								   (ibookmark->fCustomValueTwo,
								    out_customValueTwo,
						   			in_out_customValueTwoLen);

		/* get third custom value */
		EBLBookmarkCategoryManager_getStringAndLength
								   (ibookmark->fCustomValueThree,
								    out_customValueThree,
						   			in_out_customValueThreeLen);

		slim_handle_unlock(iself->fCategories);
		slim_handle_unlock(bookmark);
	}
	else
	{
		out_url = slim_nil;
		out_title = slim_nil;
		out_description = slim_nil;
		out_customValueOne = slim_nil;
		out_customValueTwo = slim_nil;
		out_customValueThree = slim_nil;
		*in_out_urlLen = 0;

		if (in_out_titleLen != slim_nil)
		{
			*in_out_titleLen = 0;
		}
		if (in_out_descriptionLen != slim_nil)
		{
			*in_out_descriptionLen = 0;
		}
		if (in_out_customValueOneLen != slim_nil)
		{
			*in_out_customValueOneLen = 0;
		}
		if (in_out_customValueTwoLen != slim_nil)
		{
			*in_out_customValueTwoLen = 0;
		}
		if (in_out_customValueThreeLen != slim_nil)
		{
			*in_out_customValueThreeLen = 0;
		}
	}

	slim_handle_unlock(self);
}

slim_int EBLBookmarkCategoryManager_getFirstBookmark
		 (hEBLBookmarkManager self, slim_char *out_url, slim_int *in_out_urlLen,
		 slim_char *out_title, slim_int* in_out_titleLen,
		 slim_char* out_description, slim_int* in_out_descriptionLen,
		 slim_int in_category, slim_char* out_customValueOne,
		 slim_int* in_out_customValueOneLen, slim_char* out_customValueTwo,
		 slim_int* in_out_customValueTwoLen, slim_char* out_customValueThree,
		 slim_int* in_out_customValueThreeLen)
{
	slim_pix			bookmarkPix;
	sEBLBookmarkManager	*iself;
	sEBLCategory*		iCategories;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);

	bookmarkPix = EBLList_first(&iCategories[in_category].fBookmarks);

	EBLBookmarkCategory_getContentOfBookmark(self, bookmarkPix, out_url,
											 in_out_urlLen, out_title,
											 in_out_titleLen, out_description,
									 		 in_out_descriptionLen,	in_category,
									 		 out_customValueOne,
											 in_out_customValueOneLen,
									 		 out_customValueTwo,
											 in_out_customValueTwoLen,
									 		 out_customValueThree,
											 in_out_customValueThreeLen);

	iCategories[in_category].fCurrentBookmark = bookmarkPix;	
	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);

	return (slim_int)bookmarkPix;
}

slim_int EBLBookmarkCategoryManager_getNextBookmark
		 (hEBLBookmarkManager self, slim_char *out_url, slim_int *in_out_urlLen,
		 slim_char *out_title, slim_int* in_out_titleLen,
		 slim_char* out_description, slim_int* in_out_descriptionLen,
		 slim_int in_category, slim_char* out_customValueOne,
		 slim_int* in_out_customValueOneLen, slim_char* out_customValueTwo,
		 slim_int* in_out_customValueTwoLen, slim_char* out_customValueThree,
		 slim_int* in_out_customValueThreeLen)
{

	slim_pix			bookmarkPix = 0;
	sEBLBookmarkManager	*iself;
	sEBLCategory			*iCategories;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);
	if (iCategories[in_category].fCurrentBookmark)
	{
		bookmarkPix = EBLList_next(&iCategories[in_category].fBookmarks,
					  iCategories[in_category].fCurrentBookmark);

		/* if length is 0, dont set current bookmark */
		if ((*in_out_urlLen > 0) && (bookmarkPix != 0))
		{
			iCategories[in_category].fCurrentBookmark = bookmarkPix;
		}

		EBLBookmarkCategory_getContentOfBookmark(self, bookmarkPix, out_url,
											 in_out_urlLen, out_title,
											 in_out_titleLen, out_description,
									 		 in_out_descriptionLen,	in_category,
									 		 out_customValueOne,
											 in_out_customValueOneLen,
									 		 out_customValueTwo,
											 in_out_customValueTwoLen,
									 		 out_customValueThree,
											 in_out_customValueThreeLen);
	}

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);

	return (slim_int)bookmarkPix;
}

slim_int EBLBookmarkCategoryManager_getNthBookmark
		 (hEBLBookmarkManager self, slim_int in_id, slim_char *out_url,
		 slim_int *in_out_urlLen, slim_char *out_title,
		 slim_int* in_out_titleLen, slim_char* out_description,
		 slim_int* in_out_descriptionLen, slim_int in_category,
		 slim_char* out_customValueOne, slim_int* in_out_customValueOneLen,
		 slim_char* out_customValueTwo, slim_int* in_out_customValueTwoLen,
		 slim_char* out_customValueThree, slim_int* in_out_customValueThreeLen)
{

	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;
    slim_int			id = 0;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);
		
	if (EBLList_order(&iCategories[in_category].fBookmarks, (slim_pix)in_id) > -1)
	{
		id = in_id;

	/* if length is 0, dont set current bookmark */
	if ((*in_out_urlLen > 0) && (id != 0))
	{
		iCategories[in_category].fCurrentBookmark = (slim_pix)id;
	}

	EBLBookmarkCategory_getContentOfBookmark(self, (slim_pix)id, out_url,
										 in_out_urlLen, out_title,
										 in_out_titleLen, out_description,
								 		 in_out_descriptionLen,	in_category,
								 		 out_customValueOne,
										 in_out_customValueOneLen,
								 		 out_customValueTwo,
										 in_out_customValueTwoLen,
								 		 out_customValueThree,
										 in_out_customValueThreeLen);
	}
	
	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);
	
	return id;
}

slim_int EBLBookmarkCategoryManager_getBookmarkIndex
		 (hEBLBookmarkManager self, slim_int in_pix, slim_int in_category)
{
	
	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;
	slim_int			id = -1;
	
	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);
	id = EBLList_order(&iCategories[in_category].fBookmarks, (slim_pix)in_pix);
	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);
	
	return id;
}

slim_int EBLBookmarkCategoryManager_getBookmarkPixByIndex
		 (hEBLBookmarkManager self, slim_int in_index, slim_int in_category)
{
	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;
	slim_pix			ret_pix;
	slim_int			ret = 0;
	
	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);
	ret_pix = EBLList_nth(&iCategories[in_category].fBookmarks, in_index);

	if((slim_int)ret_pix > 0)
	{
		ret = (slim_int)ret_pix;
	}
	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);

	return ret;
}

slim_int EBLBookmarkCategoryManager_getCountBookmarksInCategory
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

slim_int EBLBookmarkCategoryManager_countAllBookmarks(hEBLBookmarkManager self)
{
	slim_int ret = 0;
	sEBLBookmarkManager* iself = slim_handle_lock(self);
	ret = iself->fCurrentNumberOfBookmarks;
	slim_handle_unlock(self);
	return ret;
}

slim_int EBLBookmarkCategoryManager_getBookmarkIfExists
		 (hEBLBookmarkManager self, slim_char* in_url, slim_int* out_category)
{
	slim_int			retval = 0;
	sEBLBookmarkManager* iself;
	slim_int			i, j;
	slim_int			max;
	slim_pix			pix;
	hEBLBookmark			bmItem;
	sEBLBookmark*		ibmItem;
	sEBLCategory*		iCategories;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);

	for (j = 1; j < iself->fCurrentNumberCategories; j++)
	{
		max = EBLList_length(&iCategories[j].fBookmarks);

		/* Are bookmarks available? */
		if (max > 0)
		{
			for ( i = 0; i < max; i++ )
			{		
				pix = EBLList_nth(&iCategories[j].fBookmarks, i);
				EBLList_getItem(&iCategories[j].fBookmarks, pix, &bmItem);

				ibmItem = slim_handle_lock(bmItem);

				if(in_url)
				{
					if (!slim_strcmp(in_url, TString_Lock(ibmItem->fURL)))
					{
						retval = (slim_int)pix;	
						if (out_category)
						{
							*out_category = j;
						}
						/*because return the first matching, should break here.*/
						break;
					}
				}

				TString_Unlock(ibmItem->fURL);
				slim_handle_unlock(bmItem);

				if (retval != 0)
				{
					i = max;
					j = iself->fCurrentNumberCategories;
				}
			}
		}
	}

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);
	return retval;
}


