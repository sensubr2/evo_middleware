/*
	ebldownloader.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"

#ifdef EBL_USE_DOWNLOADER

#include "eblprivate.h"
#include "ebldownloader.h"
#include <slim/libnf.h>

slim_bool EBLDownloader_initialize(hEBLDownloader* self, hEBL ebl)
{
	slim_bool ret = slim_false;
#ifndef SLIM_CONFIG_USE_DOWNLOAD_LIB
	
	TDownloadEntry entry;
	slim_pix entry_pix;
	sEBL* iBrowser;
	sEBLDownloader* iself;

	iBrowser = slim_handle_lock(ebl);
	*self = slim_handle_zeroalloc(sizeof(sEBLDownloader));
	if (*self)
	{
		iself = (sEBLDownloader*)slim_handle_lock(*self);

		TDownloader_InitializeByBrowser(&iself->fDownloader, iBrowser->browserLib->fBrowser);

 		TDownloadEntry_Initialize(&entry, SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_USER, SLIM_MIME_UNKNOWN, SLIM_T(""));
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
		TDownloader_RegisterEntry(&iself->fDownloader, &entry);
#else
 		entry_pix = TDownloader_RegisterEntry(&iself->fDownloader, &entry);
#endif
 		TDownloadEntry_Finalize(&entry);
/*
  		if (entry_pix != slim_pix_nil)
  			TDownloader_RegisterDownloadHandler(&iself->fDownloader, entry_pix);
*/
		TDownloadEntry_Initialize(&entry, SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL, SLIM_MIME_APPLICATION_ZIP, SLIM_T("zip"));
		entry_pix = TDownloader_RegisterEntry(&iself->fDownloader, &entry);
		TDownloadEntry_Finalize(&entry);
		if (entry_pix != slim_pix_nil)
			TDownloader_RegisterDownloadHandler(&iself->fDownloader, entry_pix);

		TDownloadEntry_Initialize(&entry, SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL, SLIM_MIME_APPLICATION_X_GZIP, SLIM_T("gz gzip tgz ipk kml"));
		entry_pix = TDownloader_RegisterEntry(&iself->fDownloader, &entry);
		TDownloadEntry_Finalize(&entry);
		if (entry_pix != slim_pix_nil)
			TDownloader_RegisterDownloadHandler(&iself->fDownloader, entry_pix);

		TDownloadEntry_Initialize(&entry, SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL, SLIM_MIME_APPLICATION_PDF,
								  SLIM_T("pdf"));

		/* iself->fAutoDelete = slim_true; */

		entry_pix = TDownloader_RegisterEntry(&iself->fDownloader, &entry);
		TDownloadEntry_Finalize(&entry);
		if (entry_pix != slim_pix_nil)
			TDownloader_RegisterDownloadHandler(&iself->fDownloader, entry_pix);

		slim_handle_unlock(*self);
		ret = slim_true;
	}
#endif /* SLIM_CONFIG_USE_DOWNLOAD_LIB */

	return ret;
}

void EBLDownloader_finalize(hEBLDownloader self)
{
	sEBLDownloader* iself;
	iself = (sEBLDownloader*)slim_handle_lock(self);
	TDownloader_Finalize(&iself->fDownloader);
	slim_handle_unlock(self);
	slim_handle_free(self);
}

void EBLDownloader_coreCommandHandler(TBrowserCommandHandler *in_self,
									  TBrowserCommand *in_cmd,
									  TBrowserReply *in_reply)
{
	hEBL				ebl;
	sEBL				*iebl;
	sEBLDownloader			*downloader = slim_nil;
	sEBLDownloaderEvent		event;
	TDownloadItem			*item = slim_nil;
	EBL_onDownloadType	proc = slim_nil;
	void					*arg = slim_nil;

	ebl = (slim_handle)in_self->fUserData;
	iebl = (sEBL*)slim_handle_lock(ebl);
	if (iebl->fDownloader)
	{
		downloader = (sEBLDownloader*)slim_handle_lock(iebl->fDownloader);
		proc = downloader->downloadproc;
		arg = downloader->downloadproc_arg;
	}

	switch (in_cmd->fCommandID)
	{
		case SLIM_DWNLDR_QUERY_CONTENT_REQUEST:
		{
			((TBrowserReply_Dwnldr_ContentRequest *)in_reply)->fDoRequest = slim_true;
			break;
		}
		case SLIM_DWNLDR_NOTIFY_CONTENT_AVAIL:
		{
			SLIM_DP(("DL Content Avail"));
			break;
		}
		case SLIM_DWNLDR_NOTIFY_CONTENT_TYPEAVAIL:
				{
					TBrowserCommand_Dwnldr_ContentTypeAvail *cmd;
					TString filename;
					slim_int err;
					slim_int type;
					slim_bool deleted = slim_false;
					TStreamContent StreamContent;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE
					cmd = slim_nil;
					filename = slim_nil;
					err = SLIM_E_OK;
					type = SLIM_MIME_UNKNOWN;
					StreamContent = slim_nil;
#endif


					slim_memset(&event, 0, sizeof(sEBLDownloaderEvent));

					cmd = (TBrowserCommand_Dwnldr_ContentTypeAvail *)
						in_cmd->u.User.fUserData;
					type = TDownloader_ItemMIMEType(cmd->fDownloader,
						cmd->fDownloadItemPix);
					/* SLIM_DP(("DL Content Type Avail : %d", type)); */

#if 0
					if (TDownloader_ItemFileName(cmd->fDownloader,
						cmd->fDownloadItemPix))
						break;	/* filename is already set */
#endif
				
					item = TDownloader_LockItem(&downloader->fDownloader, cmd->fDownloadItemPix);
					if (item)
					{
						slim_int tempflag = item->fFlag & SLIM_NF_BRDWNLDR_ITEM_AGAIN;
						if (tempflag != SLIM_NF_BRDWNLDR_ITEM_AGAIN)
						{
							StreamContent = TDownloader_StreamContent(cmd->fDownloader,
											cmd->fDownloadItemPix);
							if(StreamContent)
							{
								err = TStreamContent_MakeFileName(
									StreamContent, &filename);
							}
							else
								err = SLIM_E_NOMEM;
						}	

					}


					if (err == SLIM_E_NOMEM )
					{
						break;	
					}

					if (item)
					{
						slim_int tempflag = item->fFlag & SLIM_NF_BRDWNLDR_ITEM_AGAIN;
						if (tempflag == SLIM_NF_BRDWNLDR_ITEM_AGAIN)
						{
							event.fID = EBL_E_DOWNLOAD_AGAIN_ERR;
							event.fItem = (slim_int)cmd->fDownloadItemPix;
							downloader->fCurrentDownloadItemPix = cmd->fDownloadItemPix;
							item->fFlag &= ~SLIM_NF_BRDWNLDR_ITEM_AGAIN;
							event.state = item->fFlag;
							TDownloader_UnlockItem(&downloader->fDownloader, cmd->fDownloadItemPix);
							(*proc)(ebl,arg,&event);
							break;
						}
						
					}
					
					TDownloader_UnlockItem(&downloader->fDownloader, cmd->fDownloadItemPix);


					
					downloader->fCurrentDownloadItemFilename = filename;
					if (proc)
					{
						TString				TFilename = 0;
						slim_char			*filename = slim_nil;

						event.fID = EBL_E_DOWNLOAD_NEW;
						event.fItem = (slim_int)cmd->fDownloadItemPix;
						downloader->fCurrentDownloadItemPix = cmd->fDownloadItemPix;
	
						item = TDownloader_LockItem(&downloader->fDownloader, cmd->fDownloadItemPix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
						if (item)
						{
#endif
						if (item->fFileName)
						{
							filename = TFixedString_Lock(item->fFileName);
						}
						else
						{
							slim_int err = SLIM_E_OK;

							err = TStreamContent_MakeFileName(TDownloader_StreamContent(&downloader->fDownloader,
													cmd->fDownloadItemPix), &TFilename);
							
							if (err == SLIM_E_OK && TFilename)
							{
								 filename = TString_Lock(TFilename);
							}
						}
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
						}
#endif

						event.fFilename = filename;
						event.fItem = (slim_int)cmd->fDownloadItemPix;

						if (item)
						{
							if (item->fRequestedURL)
							{
								event.fURL = TURLString_Lock(item->fRequestedURL);
							}
#ifdef ASE_SLIM_CONFIG_USE_PATCHES_Bug1042
							if(item->fTotalLength == -1)
								item->fPartialLength = 0; 
#endif
							event.totallen = item->fTotalLength;
							event.currentlen = item->fCurrentLength + item->fPartialLength;
							event.state = item->fFlag;
						}

						(*proc)(ebl,arg,&event);

						if (item)
						{
							if (item->fFileName)
							{
								TFixedString_Unlock(item->fFileName);
							}
							else
							{
								if (TFilename)
								{
									TString_Unlock(TFilename);
								}
							}
							if (item->fRequestedURL)
							{
								TURLString_Unlock(item->fRequestedURL);
							}
						}

						downloader->fCurrentDownloadItemPix = slim_nil;

						TDownloader_UnlockItem(&downloader->fDownloader, cmd->fDownloadItemPix);
					}

					if (downloader->fCurrentDownloadItemFilename)
					{
						TString_Unlock(downloader->fCurrentDownloadItemFilename);
						TString_Delete(downloader->fCurrentDownloadItemFilename);
					}
					if ((!deleted) && (!(TDownloader_ItemFileName(cmd->fDownloader,
						cmd->fDownloadItemPix))))
					{
						TDownloader_StopItem(cmd->fDownloader,
							cmd->fDownloadItemPix);
						TDownloader_DeleteItem(cmd->fDownloader,
							cmd->fDownloadItemPix);
					}
				}
				break;
		case SLIM_DWNLDR_NOTIFY_CONTENT_PROGRESS:
		{
			TBrowserCommand_Dwnldr_ContentProgress *cmd;
			cmd = (TBrowserCommand_Dwnldr_ContentProgress *)
				in_cmd->u.User.fUserData;

			slim_memset(&event, 0, sizeof(sEBLDownloaderEvent));

			/* SLIM_DP(("DL Content Progress")); */
			if (TDownloader_ItemFileName(cmd->fDownloader,
				cmd->fDownloadItemPix))
				TDownloader_WriteStreamData(cmd->fDownloader,
				cmd->fDownloadItemPix, SLIM_INT_MAX);
			if (proc)
			{
				item = TDownloader_LockItem(&downloader->fDownloader, cmd->fDownloadItemPix);

				event.fID = EBL_E_DOWNLOAD_PROGRESS;
				event.fItem = (slim_int)cmd->fDownloadItemPix;
				event.totallen = item->fTotalLength;
				event.currentlen = item->fCurrentLength + item->fPartialLength;
				event.state = item->fFlag;

				TDownloader_UnlockItem(&downloader->fDownloader, cmd->fDownloadItemPix);

				downloader->fCurrentDownloadItemPix =
					cmd->fDownloadItemPix;

				(*proc)(ebl,arg,&event);
				downloader->fCurrentDownloadItemPix = slim_nil;
			}
			break;
		}
		case SLIM_DWNLDR_NOTIFY_CONTENT_DONE:
			{
				slim_char *s;
				TBrowserCommand_Dwnldr_ContentDone *cmd;
				cmd = (TBrowserCommand_Dwnldr_ContentDone *)
					in_cmd->u.User.fUserData;

				slim_memset(&event, 0, sizeof(sEBLDownloaderEvent));

				if (TDownloader_ItemFileName(cmd->fDownloader,
					cmd->fDownloadItemPix))
					TDownloader_WriteStreamData(cmd->fDownloader,
					cmd->fDownloadItemPix, SLIM_INT_MAX);
				s = TURLString_Lock(TDownloader_ItemURL(cmd->fDownloader,
					cmd->fDownloadItemPix));
				TURLString_Unlock(TDownloader_ItemURL(cmd->fDownloader,
					cmd->fDownloadItemPix));
				if (proc)
				{
					event.fID = EBL_E_DOWNLOAD_COMPLETED;
					event.fItem = (slim_int)cmd->fDownloadItemPix;

					item = TDownloader_LockItem(&downloader->fDownloader, cmd->fDownloadItemPix);
					event.state = item->fFlag;
					event.currentlen = item->fPartialLength + item->fCurrentLength;

					TDownloader_UnlockItem(&downloader->fDownloader, cmd->fDownloadItemPix);

					downloader->fCurrentDownloadItemPix =
						cmd->fDownloadItemPix;
					(*proc)(ebl,arg,&event);
					downloader->fCurrentDownloadItemPix = slim_nil;
				}

/*				if (downloader->fAutoDelete == slim_true) */
				if ((slim_int)(item->fFlag & SLIM_NF_BRDWNLDR_FLAG_COMPLETE) == SLIM_NF_BRDWNLDR_FLAG_COMPLETE)
				{ 
    					TDownloader_DeleteItem(cmd->fDownloader,
    						cmd->fDownloadItemPix);
					if (proc)
					{
						event.fID = EBL_E_DOWNLOAD_UPDATELIST;
						event.fItem = (slim_int)cmd->fDownloadItemPix;
						event.state = item->fFlag;
						downloader->fCurrentDownloadItemPix =
							cmd->fDownloadItemPix;
						(*proc)(ebl,arg,&event);
						downloader->fCurrentDownloadItemPix = slim_nil;
					}
				}
			}
			break;
	}
	if (iebl->fDownloader)
	{
		slim_handle_unlock(iebl->fDownloader);
	}
	slim_handle_unlock(ebl);
}

slim_bool EBL_addDownloadEntry(hEBL self, slim_int in_mimetype,
									slim_char* in_extensions)
{
	TDownloadEntry entry;
	slim_pix entry_pix;
	sEBLDownloader* downloader;
	sEBL* iBrowser;
	slim_bool ret = slim_false;

	iBrowser = slim_handle_lock(self);
	downloader = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);

	TDownloadEntry_Initialize(&entry,
		SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL, in_mimetype, in_extensions);
	entry_pix = TDownloader_RegisterEntry(&downloader->fDownloader, &entry);
	TDownloadEntry_Finalize(&entry);
	if (entry_pix != slim_pix_nil)
	{
		TDownloader_RegisterDownloadHandler(&downloader->fDownloader,
			entry_pix);
	}

	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
	if (entry_pix)
	{
		ret = slim_true;
	}
	return ret;
}

slim_bool EBL_addDownloadEntryWithMIMERegistration
		  (hEBL self, slim_char* in_mimetype, slim_char* in_extensions)
{
	TDownloadEntry entry;
	slim_pix entry_pix;
	sEBLDownloader* downloader;
	sEBL* iBrowser;
	slim_bool ret = slim_false;
	slim_int mime_id;

	iBrowser = slim_handle_lock(self);
	downloader = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	mime_id = MIMEInfo_Register
			  (downloader->fDownloader.fContentClass->fMIMEInfoClass,
			  in_mimetype, in_extensions, SLIM_MIME_UNKNOWN);
	if (mime_id == SLIM_MIME_UNKNOWN)
	{
		slim_handle_unlock(iBrowser->fDownloader);
		slim_handle_unlock(self);
		return slim_false;
	}


	TDownloadEntry_Initialize(&entry,
		SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_CONTHNDL, mime_id, in_extensions);
	entry_pix = TDownloader_RegisterEntry(&downloader->fDownloader, &entry);
	TDownloadEntry_Finalize(&entry);
	if (entry_pix != slim_pix_nil)
	{
		TDownloader_RegisterDownloadHandler(&downloader->fDownloader,
			entry_pix);
	}

	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
	if (entry_pix)
	{
		ret = slim_true;
	}
	return ret;
}

void EBL_stopDownloadItem(hEBL self, slim_int in_downloaditem)
{
	sEBL			*ebl;
	sEBLDownloader		*downloader;
	sEBLDownloaderEvent event;
	TDownloadItem		*item = slim_nil;

	if (in_downloaditem > 0)
	{
		ebl = (sEBL*)slim_handle_lock(self);
		if (ebl->fDownloader)
		{
			downloader = (sEBLDownloader*)slim_handle_lock(ebl->fDownloader);
			TDownloader_StopItem(&downloader->fDownloader,
				(slim_pix)in_downloaditem);
			if (downloader->downloadproc)
			{
				slim_memset(&event, 0, sizeof(sEBLDownloaderEvent));

				event.fID = EBL_E_DOWNLOAD_UPDATELIST;
				event.fItem = in_downloaditem;

				item = TDownloader_LockItem(&downloader->fDownloader, (slim_pix)in_downloaditem);
#ifdef ASE_SLIM_CONFIG_USE_PATCHES_Bug1042
				item->fStatus = 1;
#endif
				event.state = item->fFlag;
				event.currentlen = item->fPartialLength + item->fCurrentLength;
				TDownloader_UnlockItem(&downloader->fDownloader, (slim_pix)in_downloaditem);

				(*downloader->downloadproc)(self,downloader->downloadproc_arg,
											&event);
			}
			slim_handle_unlock(ebl->fDownloader);
		}
		slim_handle_unlock(self);
	}
}

slim_int EBL_startDownloadItem(hEBL self, slim_int in_downloaditem)
{
	sEBL			*ebl;
	sEBLDownloader		*downloader;
	sEBLDownloaderEvent event;
	TDownloadItem		*item = slim_nil;

	ebl = (sEBL*)slim_handle_lock(self);
	if (ebl->fDownloader)
	{
		downloader = (sEBLDownloader*)slim_handle_lock(ebl->fDownloader);
		TDownloader_StartItemX(&downloader->fDownloader,
			(slim_pix)in_downloaditem, slim_true);
		if (downloader->downloadproc)
		{
			slim_memset(&event, 0, sizeof(sEBLDownloaderEvent));

			event.fID = EBL_E_DOWNLOAD_UPDATELIST;
			event.fItem = in_downloaditem;

			item = TDownloader_LockItem(&downloader->fDownloader, (slim_pix)in_downloaditem);
#ifdef ASE_SLIM_CONFIG_USE_PATCHES_Bug1042
			item->fStatus = 0;
#endif
			event.state = item->fFlag;
			event.currentlen = item->fPartialLength + item->fCurrentLength;
			TDownloader_UnlockItem(&downloader->fDownloader, (slim_pix)in_downloaditem);

			(*downloader->downloadproc)(self,downloader->downloadproc_arg,
										&event);
		}
		slim_handle_unlock(ebl->fDownloader);
	}
	slim_handle_unlock(self);

	return SLIM_E_OK;
}




void EBL_deleteDownloadItem(hEBL self, slim_int in_downloaditem)
{
	sEBL			*ebl;
	sEBLDownloader		*downloader;
	sEBLDownloaderEvent event;
	TDownloadItem		*item = slim_nil;

	if (in_downloaditem)
	{
		ebl = (sEBL*)slim_handle_lock(self);
		if (ebl->fDownloader)
		{
			downloader = (sEBLDownloader*)slim_handle_lock(ebl->fDownloader);
			TDownloader_DeleteItem(&downloader->fDownloader,
				(slim_pix)in_downloaditem);
			if (downloader->downloadproc)
			{
				slim_memset(&event, 0, sizeof(sEBLDownloaderEvent));

				event.fID = EBL_E_DOWNLOAD_UPDATELIST;
				event.fItem = in_downloaditem;

				item = TDownloader_LockItem(&downloader->fDownloader, (slim_pix)in_downloaditem);
				event.state = item->fFlag;
				event.currentlen = item->fPartialLength + item->fCurrentLength;

				slimFileClosePeer(item->fFileDesc);
				item->fFileDesc = -1;

				TDownloader_UnlockItem(&downloader->fDownloader, (slim_pix)in_downloaditem);

				(*downloader->downloadproc)(self,downloader->downloadproc_arg,
											&event);
			}
			slim_handle_unlock(ebl->fDownloader);
		}
		slim_handle_unlock(self);
	}
}

slim_int EBL_setDownloadFileName(hEBL self, slim_char* in_filename)
{
	sEBL* ebl;
	sEBLDownloader* downloader;
	slim_int ret = SLIM_E_GENERIC;
	ebl = (sEBL*)slim_handle_lock(self);
	if (ebl->fDownloader)
	{
		downloader = (sEBLDownloader*)slim_handle_lock(ebl->fDownloader);
		if (downloader->fCurrentDownloadItemFilename)
		{
			TString_Delete(downloader->fCurrentDownloadItemFilename);
		}
		downloader->fCurrentDownloadItemFilename = String_NewCS(in_filename);
		if (downloader->fCurrentDownloadItemPix)
		{
			ret = TDownloader_SetFileName(&downloader->fDownloader,
				downloader->fCurrentDownloadItemPix,
				in_filename);
		}
		slim_handle_unlock(ebl->fDownloader);
	}
	slim_handle_unlock(self);
	return ret;
}

void EBL_getDownloadFileName(hEBL self, slim_char* out_filename,
								  slim_int* inout_filenamelen)
{
	sEBL* ebl;
	sEBLDownloader* downloader;
	slim_char* s;
	slim_int len;
	ebl = (sEBL*)slim_handle_lock(self);
	if (ebl->fDownloader)
	{
		downloader = (sEBLDownloader*)slim_handle_lock(ebl->fDownloader);
		if (downloader->fCurrentDownloadItemFilename)
		{
			s = TString_Lock(downloader->fCurrentDownloadItemFilename);
			len = slim_strlen(s) + 1;
			if (out_filename && (*inout_filenamelen >= len))
			{
				slim_memcpy(out_filename,s,len);
			}
			TString_Unlock(downloader->fCurrentDownloadItemFilename);
			*inout_filenamelen = len;
		}
		else
		{
			*inout_filenamelen = 0;
		}
		slim_handle_unlock(ebl->fDownloader);
	}
	slim_handle_unlock(self);
}

void EBL_getDownloadFileNameByPix(hEBL self, slim_pix in_pix,
									   slim_char* out_filename,
									   slim_int* inout_filenamelen)
{
	sEBL* ebl;
	sEBLDownloader* downloader;
	TDownloadItem *item;

	ebl = (sEBL*)slim_handle_lock(self);
	if (ebl->fDownloader)
	{
		downloader = (sEBLDownloader*)slim_handle_lock(ebl->fDownloader);
		item = TDownloader_LockItem(&downloader->fDownloader, in_pix);

		if (item->fFileName)
		{
			if (inout_filenamelen)
			{
				*inout_filenamelen = TFixedString_Length(item->fFileName);
			}
			if (out_filename)
			{
				slim_memcpy((void *)out_filename, TFixedString_Lock(item->fFileName),
							TFixedString_Length(item->fFileName));
				out_filename[TFixedString_Length(item->fFileName)] = 0;
			}
		}

		TDownloader_UnlockItem(&downloader->fDownloader, in_pix);
		slim_handle_unlock(ebl->fDownloader);
	}

	slim_handle_unlock(self);
}

static void EBLDownloader_copyEntry(sEBLDownloader* iself,
									TDownloadEntry *entry,
									slim_char* out_mimetype,
									slim_int* inout_mimetypelen,
									slim_char* out_suffix,
									slim_int* inout_suffixlen)
{
	slim_char* s;
	slim_int len;
	s = MIMEInfo_IDToCS(iself->fDownloader.fContentClass->fMIMEInfoClass,
		entry->fMIMEType);
	len = slim_strlen(s);
	if (out_mimetype && (*inout_mimetypelen >= len+1))
	{
		slim_memcpy(out_mimetype,s,len+1);
	}
	*inout_mimetypelen = len + 1;
	s = entry->fSuffix;
	len = slim_strlen(s);
	if (out_suffix && (*inout_suffixlen>= len+1))
	{
		slim_memcpy(out_suffix,s,len+1);
	}
	*inout_suffixlen = len + 1;
}

slim_int EBL_getFirstDownloadEntry(hEBL self)
{
	sEBL* iBrowser;
	sEBLDownloader* iself;

	iBrowser = (sEBL*)slim_handle_lock(self);
	iself = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	iself->fCurrentEntry = TDownloader_FirstChild(&iself->fDownloader,
		iself->fDownloader.fEntryList);
	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
	return (slim_int)iself->fCurrentEntry;
}

slim_int EBL_getNextDownloadEntry(hEBL self)
{
	sEBL* iBrowser;
	sEBLDownloader* iself;

	iBrowser = (sEBL*)slim_handle_lock(self);
	iself = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	iself->fCurrentEntry = TDownloader_NextItem(&iself->fDownloader,
		(slim_pix)iself->fCurrentEntry);
	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
	return (slim_int)iself->fCurrentEntry;
}

void EBL_getDownloadEntryData(hEBL self,
									 slim_char* out_mimetype,
									 slim_int* inout_mimetypelen,
									 slim_char* out_suffix,
									 slim_int* inout_suffixlen)
{
	sEBL* iBrowser;
	sEBLDownloader* iself;
	TDownloadEntry *entry;
	iBrowser = (sEBL*)slim_handle_lock(self);
	iself = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	if(iself->fCurrentEntry)
	{
		entry = TDownloader_LockItem(&iself->fDownloader,
			(slim_pix)iself->fCurrentEntry);

		EBLDownloader_copyEntry(iself,entry,out_mimetype,inout_mimetypelen,
			out_suffix,inout_suffixlen);

		TDownloader_UnlockItem(&iself->fDownloader,
			(slim_pix)iself->fCurrentEntry);
	}
	else
	{
		if (inout_mimetypelen)
			*inout_mimetypelen = 0;
		if (inout_suffixlen)
			*inout_suffixlen = 0;
	}
	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
}

static void EBLDownloader_copyItem(sEBLDownloader* iself,
									TDownloadItem *item,
									slim_char* out_url,
									slim_int* inout_urllen,
									slim_char* out_mimetype,
									slim_int* inout_mimetypelen,
									slim_char* out_filename,
									slim_int* inout_filenamelen,
									slim_int* out_totallength,
									slim_int* out_currentlength)
{
	slim_char* s;
	slim_int len;
	TURLString url;
	TFixedString filename;
	s = MIMEInfo_IDToCS(iself->fDownloader.fContentClass->fMIMEInfoClass,
		item->fContentType);
	len = slim_strlen(s);
	if (out_mimetype && (*inout_mimetypelen >= len+1))
	{
		slim_memcpy(out_mimetype,s,len+1);
	}
	*inout_mimetypelen = len + 1;
	url = item->fRequestedURL;
	if (url)
	{
		s = TURLString_Lock(url);
		len = slim_strlen(s);
		if (out_url && (*inout_urllen>= len+1))
		{
			slim_memcpy(out_url,s,len+1);
		}
		TURLString_Unlock(url);
		*inout_urllen = len + 1;
	}
	else
	{
		*inout_urllen = 0;
	}
	filename = item->fFileName;
	if (filename)
	{
		s = TFixedString_Lock(filename);
		len = slim_strlen(s);
		if (out_url && (*inout_filenamelen>= len+1))
		{
			slim_memcpy(out_filename,s,len+1);
		}
		TFixedString_Unlock(filename);
		*inout_filenamelen = len + 1;
	}
	else
	{
		*inout_filenamelen = 0;
	}
	if (out_totallength)
	{
		*out_totallength = item->fTotalLength;
	}
	if (out_currentlength)
	{
		*out_currentlength = item->fCurrentLength + item->fPartialLength;
	}
}

slim_int EBL_getFirstDownloadItem(hEBL self)
{
	sEBL* iBrowser;
	sEBLDownloader* iself;

	iBrowser = (sEBL*)slim_handle_lock(self);
	iself = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	iself->fCurrentItem = TDownloader_FirstChild(&iself->fDownloader,
		(slim_pix)iself->fDownloader.fItemQueue);
	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
	return (slim_int)iself->fCurrentItem;
}

slim_int EBL_getNextDownloadItem(hEBL self)
{
	sEBL			*iBrowser;
	sEBLDownloader	*iself;

	iBrowser = (sEBL*)slim_handle_lock(self);
	iself = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	iself->fCurrentItem = TDownloader_NextItem(&iself->fDownloader,
		(slim_pix)iself->fCurrentItem);
	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
	return (slim_int)iself->fCurrentItem;
}

void EBL_getDownloadItemData(hEBL self,
									slim_char* out_url,
									slim_int* inout_urllen,
									slim_char* out_mimetype,
									slim_int* inout_mimetypelen,
									slim_char* out_filename,
									slim_int* inout_filenamelen,
									slim_int* out_totallength,
									slim_int* out_currentlength)
{
	sEBL* iBrowser;
	sEBLDownloader* iself;
	TDownloadItem *item;
	iBrowser = (sEBL*)slim_handle_lock(self);
	iself = (sEBLDownloader*)slim_handle_lock(iBrowser->fDownloader);
	if(iself->fCurrentItem)
	{
		item = TDownloader_LockItem(&iself->fDownloader,
			(slim_pix)iself->fCurrentItem);

		EBLDownloader_copyItem(iself,item,out_url,inout_urllen,
			out_mimetype,inout_mimetypelen,
			out_filename,inout_filenamelen,
			out_totallength, out_currentlength);

		TDownloader_UnlockItem(&iself->fDownloader,
			(slim_pix)iself->fCurrentItem);
	}
	else
	{
		*inout_mimetypelen = 0;
		*inout_urllen = 0;
		*out_totallength = 0;
		*out_currentlength = 0;
	}
	slim_handle_unlock(iBrowser->fDownloader);
	slim_handle_unlock(self);
}

slim_pix EBL_addDownloadEntryByUser(hEBL self, unsigned char* in_url, slim_int in_length, slim_pix in_pix)
{
	TDownloader*   tdn;
	TURLString url;
	TString url_str;
	slim_pix entry_pix, item_pix;
	sEBL			*iebl = slim_nil;
	hEBLDownloader  *downloader = slim_nil;
	sEBLDownloader*  idownloader = slim_nil;

 	iebl = slim_handle_lock(self); /*get sEBL*/
	downloader = &iebl->fDownloader;
	idownloader = (sEBLDownloader*)slim_handle_lock(*downloader);
	tdn = &idownloader->fDownloader;
	url_str = String_NewSS(in_url, in_length);	 
	url = URLString_NewTS(url_str);

	entry_pix = TDownloader_FindEntry(tdn,SLIM_NF_BRDWNLDR_ENTRYTYPE_BY_USER, SLIM_MIME_UNKNOWN, SLIM_T(""));

	if (entry_pix == slim_pix_nil) {
		return entry_pix;
	}
    
	item_pix = TDownloader_AppendItemByURL(tdn, url, url);

	if (item_pix == slim_pix_nil)
		return entry_pix;
	if (in_pix == slim_nil)
		return item_pix; /*first call return entry, second call start*/
	TDownloader_BindItemAndEntry(tdn, item_pix, entry_pix);
	TDownloader_StartItem(tdn, item_pix);
		

	TURLString_Delete(url);
	TString_Delete(url_str);
 	slim_handle_unlock(*downloader);
 	slim_handle_unlock(self);
	return entry_pix;
}

#endif /* #ifdef EBL_USE_DOWNLOADER*/
