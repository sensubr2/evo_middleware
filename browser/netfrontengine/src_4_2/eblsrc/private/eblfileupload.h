/*
	eblfileupload.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblfileupload.h
*	\brief EBLFileUpload.h
*/

#ifndef EBL_FILEUPLOAD_H
#define EBL_FILEUPLOAD_H

slim_bool EBL_FileUploadEncodeFileCallback(TPageDepot *self, TPostData
										   in_postdata,	TString in_name,
										   TString in_file);

slim_bool EBL_FileUploadCheckSpecialFile(TPageDepot *self,
										 slim_char *in_FullPathName,
										 slim_int in_FullPathNameLen);

#endif
