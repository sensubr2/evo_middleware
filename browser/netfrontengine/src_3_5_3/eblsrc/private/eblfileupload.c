/*
	eblfileupload.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include "ebl.h"
#include "eblprivate.h"

slim_char* FilenameByPath(hEBL self, slim_char *in_pathname, slim_int in_len)
{
	sEBL		*iself = slim_nil;
	slim_char		*str = slim_nil;

#ifdef EBL_USE_FILE_UPLOAD

	slim_split_ss ss[2];
	
	SLIM_SPLIT_SS_SET(ss[0], in_pathname, in_len);

	iself = slim_handle_lock(self);

	if(slim_rsplbefore_char(ss, (slim_int)iself->envSettings.platformSeparator[0]))
	{
		str = ss[1].s;
	}

	slim_handle_unlock(self);

#endif

	return str;
}

slim_bool EBL_FileUploadEncodeFileCallback(TPageDepot *self, TPostData
											   in_postdata,	TString in_name,
											   TString in_file)
{
	slim_bool result = slim_false;

#ifdef EBL_USE_FILE_UPLOAD

	hEBL		ebl;
	slim_char	*mimetype;
	slim_char	*fullpath;
	slim_char	*filename;
	slim_int	mime_len, name_len, fullpath_len;

	ebl = (hEBL)self->fPane->fBrowserWindow->fUserData;

	fullpath = TString_Lock(in_file);
	fullpath_len = TString_Length(in_file);
	mimetype = (slim_char*)"";
	mime_len = 0;
	filename = FilenameByPath(ebl, fullpath, fullpath_len);
	name_len = (filename == slim_nil) ?  0 : slim_strlen(filename);

	result = (TPostData_AppendFileData(in_postdata, 
						TString_Lock(in_name), TString_Length(in_name),
						filename, name_len,
						mimetype, mime_len,
						fullpath, fullpath_len)
			  == SLIM_E_OK);

	TString_Unlock(in_name);
	TString_Unlock(in_file);

#endif

	return result;
}

slim_bool EBL_FileUploadCheckSpecialFile(TPageDepot *self,
											 slim_char *in_FullPathName,
											 slim_int in_FullPathNameLen)
{
	/* Nothing to do */
	(void)self;
	(void)in_FullPathName;
	(void)in_FullPathNameLen;

	return slim_true;
}
