/*
        slim_pictp_rominfo.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/pictp.h>


slim_bool
PictpChannel_DefaultGetInfo(TURLString in_url, TPictgramInfo *out_info)
{
	TPictpInfo *rominfo;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_bool supported;

	slim_split_url_ss(TURLString_Locate(in_url), TURLString_Length(in_url), ss);
	supported = (ss[SLIM_SPLITURL_HOST].len < 1
		     || slim_ss_streq_cs(ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len, SLIM_T("www.wapforum.org")) );
	SLIM_SS_INC(ss[SLIM_SPLITURL_PATH].s, ss[SLIM_SPLITURL_PATH].len);
	rominfo = PictpInfo_CaseFindSS(ss[SLIM_SPLITURL_PATH].s, ss[SLIM_SPLITURL_PATH].len);
	TURLString_Unlocate(in_url);

	if(!supported || !rominfo)
		return slim_false;
	out_info->fID = (slim_opaque)rominfo;
	out_info->fSize = rominfo->fSize;
	out_info->fMIMEType = rominfo->fMIMEType;
	return slim_true;
}

slim_int
PictpChannel_DefaultRead(TPictgramInfo *in_info, slim_int in_offset, void *out_buf, slim_int in_buf_len)
{
	slim_int read_len;
	TPictpInfo *pictpinfo = (TPictpInfo *)in_info->fID;
	if(!pictpinfo)
		return 0;
	read_len = SLIM_MIN(in_buf_len, in_info->fSize - in_offset);
	slim_memcpy(out_buf, (void *)&cSlim_PictpDataTable[pictpinfo->fOffset + in_offset], read_len);
	return read_len;
}

SLIM_API void
PictpChannel_SetDefaultPictogram(TPictpChannelClass *in_class)
{
	PictpChannel_SetGetInfoProc(in_class, PictpChannel_DefaultGetInfo);
	PictpChannel_SetReadProc(in_class, PictpChannel_DefaultRead);
}
