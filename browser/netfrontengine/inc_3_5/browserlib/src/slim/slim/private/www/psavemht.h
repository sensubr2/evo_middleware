/*
	psavemht.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef PAGESAVE_MHT_H_PRIVATE
#define PAGESAVE_MHT_H_PRIVATE

#define SLIM_MIME_ONELINE_LEN (76)
#define SLIM_MIME_LEN 		 (SLIM_MIME_ONELINE_LEN + SLIM_MIME_CRLF_LEN)
#define BASE64_READ_ONELINE_LEN (57)

/* util */

#define TMimePartPosInfo_StartPos(self)				(TPageSaveItemPosInfo_StartPos(self))
#define TMimePartPosInfo_EndPos(self)				(TPageSaveItemPosInfo_EndPos(self))
#define TMimePartPosInfo_StartPosIsUnknown(self)	(TPageSaveItemPosInfo_StartPosIsUnknown(self))
#define TMimePartPosInfo_EndPosIsUnknown(self)		(TPageSaveItemPosInfo_EndPosIsUnknown(self))
#define TMimePartPosInfo_SetStartPos(self, pos)		(TPageSaveItemPosInfo_SetStartPos((self),(pos)))
#define TMimePartPosInfo_SetEndPos(self, pos)		(TPageSaveItemPosInfo_SetEndPos((self),(pos)))
#define TMimePartPosInfo_Reset(self)				(TPageSaveItemPosInfo_Reset(self))

/* parse */

/* calc */

/* codec */
#define FILL_COLUMN (74)

enum
{
	SLIM_MIME_CODEC_7BIT,
	SLIM_MIME_CODEC_8BIT,
	SLIM_MIME_CODEC_BINARY,
	SLIM_MIME_CODEC_QUOTED_PRINTABLE,
	SLIM_MIME_CODEC_BASE64,
	SLIM_MIME_CODEC_EXTENSION
};

#define TMimeCodecData_Lock(self) ((slim_char *)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeCodecData_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))



/* header */
/* message header */

#define TMimeMessageHeaderParameter_Lock(self) ((piTMimeMessageHeaderParameter)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeMessageHeaderParameter_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TMimeMessageHeaderParameter_Locate(self) ((piTMimeMessageHeaderParameter)slim_vhandle_locate((slim_vhandle)(self)))
#define TMimeMessageHeaderParameter_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))

#define TMimeMessageHeader_Lock(self) ((piTMimeMessageHeader)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeMessageHeader_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TMimeMessageHeader_Locate(self) ((piTMimeMessageHeader)slim_vhandle_locate((slim_vhandle)(self)))
#define TMimeMessageHeader_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))

/* only set parameter values */

/* parse parameter */
typedef slim_int (*TMimeMessageHeaderParseProc)(piTMimeMessageHeader self,slim_char *in_par,slim_int in_len);
/* after parameter parse */

/* mime header */
#define TMimeHeader_Lock(self) ((piTMimeHeader)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeHeader_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TMimeHeader_Locate(self) ((piTMimeHeader)slim_vhandle_locate((slim_vhandle)(self)))
#define TMimeHeader_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))
/* only set name and values */
/* parse parameter */



#define TMimeHeader_GetContentType(self) (TMimeHeader_SearchNth((self),SLIM_T("Content-Type"),12,0))
#define TMimeHeader_GetContentTransferEncoding(self) (TMimeHeader_SearchNth((self),SLIM_T("Content-Transfer-Encoding"),25,0))

#define TMimeHeader_GetBoundary(self) (TMimeHeader_SearchParameter((self),SLIM_T("Content-Type"),12,SLIM_T("boundary"),8))


/* container */
/* MimeContent */

#define TMimeContent_Lock(self) ((piTMimeContent)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeContent_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TMimeContent_Locate(self) ((piTMimeContent)slim_vhandle_locate((slim_vhandle)(self)))
#define TMimeContent_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))


/* MimeContainer */

#define TMimeContainer_Lock(self) ((piTMimeContainer)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeContainer_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TMimeContainer_Locate(self) ((piTMimeContainer)slim_vhandle_locate((slim_vhandle)(self)))
#define TMimeContainer_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))

#define TMimeContainer_GetContentLocation(self) (TMimeContainer_GetHeaderValue((self),SLIM_T("Content-Location"),16))
#define TMimeContainer_GetContentID(self) (TMimeContainer_GetHeaderValue((self),SLIM_T("Content-ID"),10))
#define TMimeContainer_GetMessageID(self) (TMimeContainer_GetHeaderValue((self),SLIM_T("Message-ID"),10))


#define TMimeContainerFactory_Lock(self) ((piTMimeContainerFactory)slim_vhandle_lock((slim_vhandle)(self)))
#define TMimeContainerFactory_Unlock(self) (slim_vhandle_unlock((slim_vhandle)(self)))
#define TMimeContainerFactory_Locate(self) ((piTMimeContainerFactory)slim_vhandle_locate((slim_vhandle)(self)))
#define TMimeContainerFactory_Unlocate(self) (slim_vhandle_unlocate((slim_vhandle)(self)))

#endif /* PAGESAVE_MHT_H__ */

