/*
	eblcategory.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#include "eblprivate.h"
#include "eblbookmarkmanager.h"
#include "eblsettingsmanager.h"

#ifdef EBL_USE_SECUREFILE_MANAGER
#include "eblsecurefilemanager.h"
#endif

slim_int EBLBookmarkCategoryManager_WriteLengthOfCategory(sEBLCategory iself,
		 slim_int in_filehandle, slim_int* inout_iWritten,
		 slim_int* inout_checksum)
{
	slim_int ret = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER
	slim_int categoryLength = 0;

	/* length of category name */
	categoryLength = calculateAlignedBufferLen(TString_Length(iself.fName)) +
					 2 * sizeof(slim_int);
	/* length of first custom value */
	categoryLength += 3 * sizeof(slim_int);
	/* length of second custom value */
	categoryLength += 3 * sizeof(slim_int);
	
	ret = EBLSecureFileManager_saveInt(in_filehandle, categoryLength,
										inout_iWritten, -1, inout_checksum);
#endif

	return ret;
}


slim_int EBLBookmarkCategoryManager_serializeAndWriteCategory
		 (sEBLCategory iself, slim_int in_filehandle, slim_int* inout_iWritten,
		  slim_int* inout_checksum)
{
	slim_int retval = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER

	/* write EBL_E_CATEGORY_BEGIN_TAG */
	retval = EBLSecureFileManager_saveInt(in_filehandle,
								EBL_E_CATEGORY_BEGIN_TAG,
			 					inout_iWritten, -1, inout_checksum);

	if (retval == EBL_BF_SECURE_FILE_OK)
	{
		/* write length of whole category */
		retval = EBLBookmarkCategoryManager_WriteLengthOfCategory(iself,
				 in_filehandle, inout_iWritten, inout_checksum);
	}
	if (retval == EBL_BF_SECURE_FILE_OK)
	{		
		/* write category name */
		retval = EBLBookmarkCategoryManager_WriteTLVText(
							in_filehandle, EBL_E_CATEGORY_NAME_TAG,
				 			iself.fName, inout_iWritten, inout_checksum);
	}
	if (retval == EBL_BF_SECURE_FILE_OK)
	{		
		/* write category first custom value */
		retval = EBLBookmarkCategoryManager_WriteTLVInt(
							in_filehandle, EBL_E_CATEGORY_CUSTOM_ONE_TAG,
				 			iself.fCustomValueOne, inout_iWritten,
							inout_checksum);
	}
		if (retval == EBL_BF_SECURE_FILE_OK)
	{		
		/* write category second custom value */
		retval = EBLBookmarkCategoryManager_WriteTLVInt(
							in_filehandle, EBL_E_CATEGORY_CUSTOM_TWO_TAG,
				 			iself.fCustomValueTwo, inout_iWritten,
							inout_checksum);
	}

#endif

	return retval;	
}

slim_int EBLBookmarkCategoryManager_SaveCategories
		 (hEBLBookmarkManager self)
{
	slim_int retval = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER

	sEBLBookmarkManager*	iself;
	sEBLCategory*		iCategories;
	slim_int			i;
	slim_int			filehandle = -1;
	slim_int			checksum;
	slim_int			iWritten = 0;
	slim_int			timestamp = 1;
	
	iself = slim_handle_lock(self);
		
	if (iself->fCategoryFileID >= 0)
	{

		filehandle = EBLSecureFileManager_openFile(iself->fSecureFileManager,
				 								   iself->fCategoryFileID,
												   SLIM_STREAM_WRITE |
												   SLIM_STREAM_CREATE,
												   &timestamp);
		if (filehandle != -1)
		{
			checksum = 0xffffffff;

			iCategories = slim_handle_lock(iself->fCategories);

			for (i = 0; i < iself->fCurrentNumberCategories; i++)
			{
				/* Serialize category data */
				if (iCategories[i].fName != 0)
				{
					retval
						= EBLBookmarkCategoryManager_serializeAndWriteCategory
						  (iCategories[i], filehandle, &iWritten, &checksum);
				}
				else
				{
					/* delete belonging bookmarkfile */
					EBLSecureFileManager_deleteFile(iself->fSecureFileManager,
									   				slim_nil,
													iCategories[i].fID);
				}

				if (retval != EBL_BF_SECURE_FILE_OK)
				{
					break;
				}
			}		
			/* At least write timestamp and checksum */
			if (retval == EBL_BF_SECURE_FILE_OK)
			{		
				retval = EBLBookmarkCategoryManager_WriteTLVInt
						 (filehandle, EBL_BF_SECURE_FILE_TIMESTAMP_TAG,
						  timestamp, &iWritten, &checksum);
			}

			if (retval == EBL_BF_SECURE_FILE_OK)
			{
				/* At least write checksum */
				retval = EBLBookmarkCategoryManager_WriteTLVInt
						 (filehandle, EBL_BF_SECURE_FILE_CHECKSUM_TAG,
						 checksum, &iWritten, 0);
			}		
			
			EBLSecureFileManager_closeFile(self, filehandle);
			slim_handle_unlock(iself->fCategories);
		}
	}

	slim_handle_unlock(self);	

#endif

	return retval;
}

slim_bool EBLBookmarkCategoryManager_expandCategories
		  (hEBL self, slim_int* inout_arraySize)
{
	slim_bool				ret = slim_true;
#ifdef EBL_USE_BOOKMARK_MANAGER
	sEBL*				iself;
	sEBLBookmarkManager*		ibookmarks;
	slim_handle				newArray;
	sEBLCategory*			arrayOrg;
	sEBLCategory*			arrayNew;
	slim_int				i;
	slim_int				expand;
	slim_int				categoriesRemaining = 999;
#if defined EBL_USE_SECUREFILE_MANAGER & defined EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager*		isettings;
	slim_char				countStr[12];
	slim_int				countStrRes;
	slim_handle				tmpFilenameHandle;
	slim_char*				tmpFilename;
	slim_int				tmpFilenameLength;
#endif

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);

#ifdef EBL_USE_SETTINGS_MANAGER
	isettings = slim_handle_lock(iself->fSettingsManager);

	/* "0" means unlimited */
	if (isettings->fEBLSettings.fMaxNumberCategories > 0)
	{
		categoriesRemaining = isettings->fEBLSettings.fMaxNumberCategories -
							  ibookmarks->fCurrentNumberCategories;
	}
#endif

	if (categoriesRemaining < EBL_C_BOOKMARK_EXPAND_CATEGORIES)
	{
		expand = categoriesRemaining;
	}
	else
	{
		expand = EBL_C_BOOKMARK_EXPAND_CATEGORIES;
	}

	if (expand > 0)
	{
		newArray = slim_handle_alloc(sizeof(sEBLCategory) * ((*inout_arraySize)
									 + expand));
		if (newArray == 0)
		{
			ret = slim_false;
		}

		if (ret == slim_true)	
		{
			arrayOrg = slim_handle_lock(ibookmarks->fCategories);
			arrayNew = slim_handle_lock(newArray);

			slim_memcpy((void*)arrayNew, (void*)arrayOrg,
						sizeof(sEBLCategory) * (*inout_arraySize));
			slim_handle_unlock(ibookmarks->fCategories);
			slim_handle_free(ibookmarks->fCategories);

			ibookmarks->fCategories = newArray;
			if (ibookmarks->fCategories == 0)
			{
				ret = slim_false;
			}
			else
			{
				/* Init new empty categories and add them to securefilemanager */
				for (i = (*inout_arraySize);
					 i < (*inout_arraySize) + expand;
					 i++)
				{
					EBLList_initialize(&arrayNew[i].fBookmarks,
									   sizeof(hEBLBookmark));
					arrayNew[i].fCurrentBookmark = 0;
					arrayNew[i].fName = 0;
					arrayNew[i].fCustomValueOne = 0;
					arrayNew[i].fCustomValueTwo = 0;

#if defined EBL_USE_SECUREFILE_MANAGER & defined EBL_USE_SETTINGS_MANAGER
					if (isettings->fEBLSettings.fBookmarkPath)
					{
						countStrRes = slim_format_int(countStr, i);
						countStr[countStrRes] = 0;
						tmpFilenameLength
						= TString_Length(isettings->fEBLSettings.fBookmarkPath)
											+ countStrRes + 3; /* "C" + "_" + NT */
						tmpFilenameHandle = slim_handle_alloc(tmpFilenameLength);

						if (tmpFilenameHandle)
						{
							tmpFilename = slim_handle_lock(tmpFilenameHandle);

							slim_strcpy(tmpFilename, TString_Lock(isettings->fEBLSettings.fBookmarkPath));
							slim_strcat(tmpFilename, (slim_char*)"C");
							slim_strcat(tmpFilename, countStr);
							slim_strcat(tmpFilename, (slim_char*)"_");
							
							arrayNew[i].fID =
							EBLSecureFileManager_AddFileToSecurefilemanager
							(iself->fSecureFileManager, tmpFilename, tmpFilenameLength);

							slim_handle_unlock(tmpFilenameHandle);
							slim_handle_free(tmpFilenameHandle);
						}
						else
						{
							ret = slim_false;
						}
					}
#endif
				}

#ifdef EBL_USE_SETTINGS_MANAGER
				slim_handle_unlock(iself->fSettingsManager);
#endif
				(*inout_arraySize) += expand; /* EBL_C_BOOKMARK_EXPAND_CATEGORIES; */
			}

			slim_handle_unlock(ibookmarks->fCategories);
		}
	}

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_int EBLBookmarkCategoryManager_ReadAndDeserializeCategories
		 (hEBL self, slim_int filehandle,
		  slim_int *inout_checksum)
{
	slim_int 			retval = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER

	slim_int			ret;
	sEBL*			iself;
	sEBLBookmarkManager* ibookmarks;
	slim_int			intValue;
	slim_byte*			bufValue = slim_nil;
	slim_handle			bufValueHandle;
	slim_char*			name = slim_nil;
	slim_int			nameLength = 0;
	slim_bool			deserializeFinished = slim_false;
	slim_int			tag;
	slim_handle			nameHandle = slim_nil;
	slim_int			customValueOne = 0;
	slim_int			customValueTwo = 0;
	slim_handle			tempHandle;
	slim_char*			tempStr;
	slim_int			alignedLen = 0;

	slim_int allTags = EBL_E_CATEGORY_BEGIN_TAG |
					   EBL_E_CATEGORY_NAME_TAG | 
					   EBL_E_CATEGORY_ID_TAG |
					   EBL_E_CATEGORY_CUSTOM_ONE_TAG |
					   EBL_E_CATEGORY_CUSTOM_TWO_TAG |
					   EBL_BF_SECURE_FILE_CHECKSUM_TAG;

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);

	/* Read all data until an error occurs or the file ends */
	retval = EBL_BF_SECURE_FILE_OK;
	while (retval == EBL_BF_SECURE_FILE_OK &&
		   deserializeFinished == slim_false)
	{
		retval = 0;
		retval = EBLBookmarkCategoryManager_searchTAG(iself->fBookmarkManager,
													  filehandle,
				 									  allTags,
													  inout_checksum);
		tag = retval;
		switch (tag)
		{
			case EBL_E_CATEGORY_NAME_TAG:
			{
				/* TAG for text found, now read length of text */
				retval = EBLSecureFileManager_loadInt(filehandle,
													  &intValue,
													  inout_checksum);

				if (retval == EBL_BF_SECURE_FILE_OK && intValue > 0)
				{
					retval = EBL_BF_SECURE_FILE_ERROR;
					bufValueHandle = slim_handle_alloc(intValue + 1);

					if (bufValueHandle)
					{

						bufValue = slim_handle_lock(bufValueHandle);

						alignedLen = calculateAlignedBufferLen(intValue);
						tempHandle = slim_handle_alloc(alignedLen);

						if (tempHandle)
						{
							tempStr = slim_handle_lock(tempHandle);
							
							retval = EBLSecureFileManager_loadBuf(filehandle,
																  alignedLen, tempStr,
																  inout_checksum);
							slim_memcpy(bufValue, tempStr, intValue);
							bufValue[intValue] = 0;

							slim_handle_unlock(tempHandle);
							slim_handle_free(tempHandle);

							if (retval == EBL_BF_SECURE_FILE_OK)
							{
								retval = EBL_BF_SECURE_FILE_ERROR;
								if (name == slim_nil)
								{
									nameLength = intValue;
									nameHandle = slim_handle_alloc(intValue + 1);

									if (nameHandle)
									{
										name = slim_handle_lock(nameHandle);
										name[nameLength] = 0;
										slim_strcpy(name, bufValue);
										retval = EBL_BF_SECURE_FILE_OK;
									}
								}
							}
						}

						slim_handle_unlock(bufValueHandle);
						slim_handle_free(bufValueHandle);
						bufValue = slim_nil;
					}
				}
			
				break;
			}
			case EBL_E_CATEGORY_CUSTOM_ONE_TAG:
			{
				retval = EBLSecureFileManager_loadInt(filehandle,
													  &intValue,
													  inout_checksum);
				retval = EBLSecureFileManager_loadInt(filehandle,
												 	  &customValueOne,
												 	  inout_checksum);
				break;
			}
			case EBL_E_CATEGORY_CUSTOM_TWO_TAG:
			{
				retval = EBLSecureFileManager_loadInt(filehandle, &intValue,
													  inout_checksum);
				retval = EBLSecureFileManager_loadInt(filehandle,
													  &customValueTwo,
													  inout_checksum);
				break;
			}
			case EBL_E_CATEGORY_BEGIN_TAG:
			{
				if (name != slim_nil || customValueOne != 0
									 || customValueTwo != 0)
				{	
					ret = EBLBookmarkCategoryManager_addCategory(self,
						  name, customValueOne, customValueTwo);
				}

				if (nameHandle)
				{
					slim_handle_unlock(nameHandle);
					slim_handle_free(nameHandle);
					nameHandle = 0;
				}

				name = slim_nil;
				nameLength = 0;
				customValueOne = 0;
				customValueTwo = 0;

				/* read length of next category */
				retval = EBLSecureFileManager_loadInt(filehandle,
													  &intValue,
			 							  			  inout_checksum);
				break;
			}
			case EBL_BF_SECURE_FILE_TIMESTAMP_TAG:
			case EBL_BF_SECURE_FILE_CHECKSUM_TAG:
			{
				if (name != slim_nil || customValueOne != 0
									 || customValueTwo != 0)
				{	

					ret = EBLBookmarkCategoryManager_addCategory(self, name,
						  customValueOne, customValueTwo);
				}

				deserializeFinished = slim_true;						
				retval = EBL_BF_SECURE_FILE_OK;					
				break;
			}
			default:
			{
				break;
			}
		}
	}

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

	if (nameHandle != slim_nil)
	{
		slim_handle_unlock(nameHandle);
		slim_handle_free(nameHandle);
	}

#endif

	return retval;
}

void EBLBookmarkManager_DeleteDefaultCategories(hEBL self)
{
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL*			iself;
	sEBLBookmarkManager*	ibookmarks;
	sEBLCategory*		iCategories;
	slim_int			i;
	
	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);
	iCategories = slim_handle_lock(ibookmarks->fCategories);

	for (i = 0; i < 1; i++)
	{
		if (iCategories[i].fName != 0)
		{
			while (EBLList_isEmpty(&iCategories[i].fBookmarks) == slim_false)
			{
				EBLList_remove(&iCategories[i].fBookmarks, 
					EBLList_first(&iCategories[i].fBookmarks));
				if (ibookmarks->fCurrentNumberOfBookmarks > 0)
				{
					ibookmarks->fCurrentNumberOfBookmarks--;
				}
			}

			/* initialize removed category */
			iCategories[i].fCurrentBookmark = 0;
			TString_Delete(iCategories[i].fName);
			iCategories[i].fName = 0;
			iCategories[i].fCustomValueOne = 0;
			iCategories[i].fCustomValueTwo = 0;

			ibookmarks->fCategoriesReserved--;
		}	
	}

	slim_handle_unlock(ibookmarks->fCategories);
	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
}

void EBLBookmarkManager_CompleteDefaultCategories(hEBL self)
{
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBL*					iself;
	sEBLBookmarkManager*	ibookmarks;
	slim_int				retInt = 0;

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);
	
	retInt = EBLBookmarkCategoryManager_addCategory(self, (slim_char*)"Default", 0, 0);

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);

#endif /* EBL_USE_BOOKMARK_MANAGER*/
}

slim_int EBLBookmarkCategoryManager_LoadCategories(hEBL self)
{
	slim_int	retval = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER
	sEBL*			iself;
	sEBLBookmarkManager* ibookmarks;
	slim_int	checksum;
	slim_int	filehandle = -1;

	iself = slim_handle_lock(self);
	ibookmarks = slim_handle_lock(iself->fBookmarkManager);

	if (ibookmarks->fCategoryFileID >= 0)
	{
		

		filehandle = EBLSecureFileManager_openFile
					 (iself->fSecureFileManager, ibookmarks->fCategoryFileID,
					  SLIM_STREAM_READ, slim_nil);

		if (filehandle != -1)
		{		
			checksum  = 0xffffffff;

			EBLBookmarkManager_DeleteDefaultCategories(self);
			retval = EBLBookmarkCategoryManager_ReadAndDeserializeCategories
					 (self, filehandle, &checksum);
			/* EBLBookmarkManager_CompleteDefaultCategories(self); */

			EBLSecureFileManager_closeFile(self, filehandle);
		}	
	}

	slim_handle_unlock(iself->fBookmarkManager);
	slim_handle_unlock(self);
	
#endif

	return retval;
}

slim_int EBLBookmarkCategoryManager_getFirstCategory
		 (hEBLBookmarkManager self, slim_char* out_categoryName,
		 slim_int* inout_categoryNameLength, slim_int* out_customValueOne,
		 slim_int* out_customValueTwo)
{
	sEBLCategory*		iCategories;
	slim_int			ret = -1, i = 0;

	if (inout_categoryNameLength != slim_nil)
	{
		sEBLBookmarkManager* iself = slim_handle_lock(self);
		iCategories = slim_handle_lock(iself->fCategories);
	
		/* get name of category */
		for (i = 0; i < iself->fCurrentNumberCategories; i++)
		{
			if (iCategories[i].fName)
			{
				EBLBookmarkCategoryManager_getStringAndLength(
										iCategories[i].fName, out_categoryName,
										inout_categoryNameLength);
			
				if (*inout_categoryNameLength >= 0)
				{
					ret = i;
				}
				if (out_customValueOne)
				{
					*out_customValueOne = iCategories[i].fCustomValueOne;
				}
				if (out_customValueTwo)
				{
					*out_customValueTwo = iCategories[i].fCustomValueTwo;
				}
		
				iself->fCurrentCategory = i;
				break;
			}
		}
		slim_handle_unlock(iself->fCategories);
		slim_handle_unlock(self);
	}

	return ret;
}

slim_int EBLBookmarkCategoryManager_getNextCategory
		 (hEBLBookmarkManager self, hEBL EBL, slim_char* inout_categoryName,
		 slim_int* inout_categoryNameLength, slim_int* out_customValueOne,
		 slim_int* out_customValueTwo)
{
	slim_int				ret = -1;
	slim_int				nextCat = -1;
	sEBL*				iEBL;
	sEBLBookmarkManager* 	iself;
	sEBLCategory*			iCategories;
	slim_int				i = 0;

	if (inout_categoryNameLength != slim_nil)
	{
		iEBL = slim_handle_lock(EBL);
		iself = slim_handle_lock(self);
		iCategories = slim_handle_lock(iself->fCategories);
		i = iself->fCurrentCategory + 1;
	
		/* Look for next used category */
		while((nextCat == -1) && (i < iself->fCurrentNumberCategories))
		{
			if (iCategories[i].fName)
			{
				/* next cat found */
				nextCat = i;
			}
			i++;
		}		

		if (nextCat != -1)
		{		
			/* get name of category */
			EBLBookmarkCategoryManager_getStringAndLength(
							iCategories[nextCat].fName,
							inout_categoryName, inout_categoryNameLength);
			
			if (*inout_categoryNameLength >= 0)
			{
				ret = nextCat;
	
				if (inout_categoryName != slim_nil)
				{
					iself->fCurrentCategory = nextCat;
				}
			}
	
			if (out_customValueOne)
			{
				*out_customValueOne = iCategories[nextCat].fCustomValueOne;
			}
			if (out_customValueTwo)
			{
				*out_customValueTwo = iCategories[nextCat].fCustomValueTwo;
			}
		}
	
		slim_handle_unlock(iself->fCategories);
		slim_handle_unlock(self);
		slim_handle_unlock(EBL);
	}

	return ret;

}

slim_int EBLBookmarkManager_getNextFreeCategory(hEBLBookmarkManager self)
{
	sEBLBookmarkManager* iself;
	sEBLCategory*		iCategories;
	slim_int category = -1;
	slim_int i = 0;

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);

	for (i = 0; i < iself->fCurrentNumberCategories; i++)
	{
		if (iCategories[i].fName == 0)
		{
			category = i;
			break;
		}
	}

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);
	return category;
}

slim_int EBLBookmarkCategoryManager_addCategory(hEBL self,
		 slim_char* in_categoryName, slim_int in_customValueOne,
		 slim_int in_customValueTwo)
{
	slim_int			ret = -1;
#ifdef EBL_USE_BOOKMARK_MANAGER

	sEBLBookmarkManager	*ibookmarks;
	slim_int			currentCat = -1;
	sEBLCategory			*iCategories;
	sEBL			*iself;
	slim_int			currentCountCategories = 0;
#ifdef EBL_USE_SETTINGS_MANAGER
	sEBLSettingsManager	*isettings;
	slim_int			countMaxCategories = 0;
#endif

	if (in_categoryName != slim_nil)
	{
		iself = slim_handle_lock(self);
		ibookmarks = slim_handle_lock(iself->fBookmarkManager);

#ifdef EBL_USE_SETTINGS_MANAGER
		isettings = slim_handle_lock(iself->fSettingsManager);
		countMaxCategories = isettings->fEBLSettings.fMaxNumberCategories;
#endif

		if ((ibookmarks->fCategoriesReserved < countMaxCategories) || (countMaxCategories == 0))
		{
			if (ibookmarks->fCategoriesReserved < ibookmarks->fCurrentNumberCategories)
			{
				currentCat = EBLBookmarkManager_getNextFreeCategory
							 (iself->fBookmarkManager);
			}
			else
			{
#ifdef EBL_USE_SETTINGS_MANAGER
				currentCountCategories = ibookmarks->fCurrentNumberCategories;
				if ((ibookmarks->fCurrentNumberCategories < countMaxCategories) || (countMaxCategories == 0))
				{
#endif
				if (EBLBookmarkCategoryManager_expandCategories
						(self, &ibookmarks->fCurrentNumberCategories))
					{
						currentCat = ibookmarks->fCurrentNumberCategories -
									 (ibookmarks->fCurrentNumberCategories - currentCountCategories);

#ifdef EBL_USE_VISUAL_BOOKMARK_MANAGER
					if (!EBLBVisualBookmarkManager_expandCategories
							(self, ibookmarks->fCurrentNumberCategories))
						{
							currentCat = -1;
							ibookmarks->fCurrentNumberCategories -=
									EBL_C_BOOKMARK_EXPAND_CATEGORIES;
						}
#endif
					}
#ifdef EBL_USE_SETTINGS_MANAGER
				}
#endif
			}
		}

#ifdef EBL_USE_SETTINGS_MANAGER
	slim_handle_unlock(iself->fSettingsManager);
#endif

		if (currentCat >= 0)
		{
			iCategories = slim_handle_lock(ibookmarks->fCategories);
			ibookmarks->fCategoriesReserved++;
			iCategories[currentCat].fCurrentBookmark = 0;
			iCategories[currentCat].fName
			= String_NewSS(in_categoryName, slim_strlen(in_categoryName));
			iCategories[currentCat].fCustomValueOne = in_customValueOne;
			iCategories[currentCat].fCustomValueTwo = in_customValueTwo;

			ret = currentCat;
			slim_handle_unlock(ibookmarks->fCategories);
		}
		slim_handle_unlock(iself->fBookmarkManager);
		slim_handle_unlock(self);
	}

#endif /* EBL_USE_BOOKMARK_MANAGER*/
	return ret;
}

slim_bool EBLBookmarkCategoryManager_deleteCategory
		  (hEBLBookmarkManager self,	slim_int in_categoryID, slim_int move)
{

	sEBLBookmarkManager*	iself;
	slim_bool			ret = slim_false;
	
	/*
	slim_pix			pix = 0;
	sEBLBookmark*		ibmItem;
	*/
	hEBLBookmark			bmItem;
	
	sEBLCategory*		iCategories;
	slim_int			retval;

	
	iself = slim_handle_lock(self);

	if (in_categoryID > 0 && in_categoryID < iself->fCurrentNumberCategories)
	{
		iCategories = slim_handle_lock(iself->fCategories);

		if (iCategories[in_categoryID].fName != 0)
		{
			while (EBLList_isEmpty(&iCategories[in_categoryID].fBookmarks)
				   == slim_false)
			{
				/*
				if ((move >= 0) && (move != in_categoryID))
				{
					if (iCategories[move].fName != 0)
					{
						EBLList_getItem(&iCategories[in_categoryID].fBookmarks,
						EBLList_first(&iCategories[in_categoryID].fBookmarks),
						&bmItem);
						
						ibmItem = slim_handle_lock(bmItem);
						ibmItem->fCategory = move;
						slim_handle_unlock(bmItem);
		
						pix = EBLList_append(&iCategories[move].fBookmarks,
											&bmItem );
					}
				}
				*/
				EBLList_getItem(&iCategories[in_categoryID].fBookmarks,
						EBLList_first(&iCategories[in_categoryID].fBookmarks),
						&bmItem);
				EBL_BOOKMARK_ITEM_FREE(bmItem);
				EBLList_remove(&iCategories[in_categoryID].fBookmarks, 
					EBLList_first(&iCategories[in_categoryID].fBookmarks));
			}

			if (iCategories[in_categoryID].fName)
			{
				TString_Delete(iCategories[in_categoryID].fName);
			}
			/*
			if ((move >= 0) && (move != in_categoryID) && (iCategories[move].fName != 0))
			{
				retval = EBLBookmarkCategoryManager_SaveFiles(self, move);
			}
			*/
#ifdef EBL_USE_SECUREFILE_MANAGER
			retval = EBLBookmarkCategoryManager_SaveFiles(self, in_categoryID);
#endif
			ret = slim_true;

			/* initialize removed category */
			iCategories[in_categoryID].fCurrentBookmark = 0;
			iCategories[in_categoryID].fName = 0;
			iCategories[in_categoryID].fCustomValueOne = 0;
			iCategories[in_categoryID].fCustomValueTwo = 0;

#ifdef EBL_USE_SECUREFILE_MANAGER
			retval = EBLBookmarkCategoryManager_SaveCategories(self);
#endif
			iself->fCategoriesReserved--;
		}	
	}

	slim_handle_unlock(self);
	return ret;
}

slim_bool EBLBookmarkCategoryManager_updateCategory(hEBLBookmarkManager self,
		 slim_int in_id, slim_char* in_categoryName,
		 slim_int in_customValueOne, slim_int in_customValueTwo)
{
	sEBLBookmarkManager* iself;
	sEBLCategory*		iCategories;
	slim_bool			ret = slim_false;
#ifdef EBL_USE_SECUREFILE_MANAGER
	slim_int			retval;
#endif

	iself = slim_handle_lock(self);
	iCategories = slim_handle_lock(iself->fCategories);

	if (iCategories[in_id].fName)
	{
		if (iCategories[in_id].fName)
		{
			TString_Delete(iCategories[in_id].fName);
		}
		iCategories[in_id].fName = String_NewSS(in_categoryName,
												slim_strlen(in_categoryName));
		iCategories[in_id].fCustomValueOne = in_customValueOne;
		iCategories[in_id].fCustomValueTwo = in_customValueTwo;

		ret = slim_true;

#ifdef EBL_USE_SECUREFILE_MANAGER
		if (iself->fCategoryFileID > 0)
		{
			retval = EBLBookmarkCategoryManager_SaveCategories(self);
			if (retval != EBL_BF_SECURE_FILE_OK)
			{
				ret = slim_false;
			}
		}
#endif
	}

	slim_handle_unlock(iself->fCategories);
	slim_handle_unlock(self);

	return ret;
}

slim_int EBLBookmarkCategoryManager_getNumCategories(hEBLBookmarkManager self)
{
	sEBLBookmarkManager* iself;
	slim_int			ret = -1; 

	iself = slim_handle_lock(self);
	ret = iself->fCategoriesReserved;
	slim_handle_unlock(self);
	return ret;
}

