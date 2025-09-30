/*
	ebldownloader.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file ebldownloader.h
*	\brief EBLDownloader.h
*/

#ifndef EBL_DOWNLOADER_H
#define EBL_DOWNLOADER_H


#include <slim/slim.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"

struct sEBLDownloader_
{
	TDownloader			fDownloader;	
	slim_pix			fCurrentEntry;
	slim_pix			fCurrentItem;
	EBL_onDownloadType		downloadproc;
	void*				downloadproc_arg;
	slim_pix			fCurrentDownloadItemPix;
	TString				fCurrentDownloadItemFilename;
	slim_bool			fAutoDelete;
};

typedef struct sEBLDownloader_ sEBLDownloader;

slim_bool EBLDownloader_initialize(hEBLDownloader* self, hEBL ebl);
void EBLDownloader_finalize(hEBLDownloader self);
void EBLDownloader_coreCommandHandler(TBrowserCommandHandler *in_self,
									  TBrowserCommand *in_cmd,
									  TBrowserReply *in_reply);

#endif
