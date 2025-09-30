/*
  viewer.h
  Copyright(c) 1996-2006 ACCESS CO., LTD.
  All rights are reserved by ACCESS CO., LTD., whether the whole or
  part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VIEWER_H
#define SLIM_WWW_VIEWER_H

SLIM_BEGIN_C_LINKAGE

/*
 * ViewerContent
 */

#define SLIM_VIEWERDATA_FLAG_FROM_SYSTEM  (0x00000001)
#define SLIM_VIEWERDATA_FLAG_FOR_SYSTEM (0x00000002)
#define SLIM_VIEWERDATA_FLAG_AS_ICON  (0x00000004)
#define SLIM_VIEWERDATA_FLAG_NO_DATA  (0x00000008)
#define SLIM_VIEWERDATA_FLAG_INCOMPLETE (0x00000010)

/* if more than 2 viewer data items have these flags, only the first encountered is applied. */
#define SLIM_VIEWERDATA_FLAG_ENABLE_BODY  (0x00000020)
#define SLIM_VIEWERDATA_FLAG_ENABLE_TITLE (0x00000040)

/* Ugh! these flags should be attributes of the text item */
#define SLIM_VIEWERDATA_SHIFT_FONTSIZE  (8)
#define SLIM_VIEWERDATA_FLAG_READONLY_MODE  (0x00000080) /* disable tabstop */
#define SLIM_VIEWERDATA_MASK_FONTSIZE (0x00000700)

#define SLIM_VIEWERDATA_MASK_INVALID_DATA (SLIM_VIEWERDATA_FLAG_NO_DATA|SLIM_VIEWERDATA_FLAG_INCOMPLETE)
#define SLIM_VIEWERDATA_MASK_ENABLE_HEADER  (SLIM_VIEWERDATA_FLAG_ENABLE_TITLE)

typedef struct TViewerContentItem_ TViewerContentItem;
struct TViewerContentItem_{
	TUserContentItem fBase;
	slim_int fFlag;
};

typedef struct iTViewerContent_ iTViewerContent;
typedef iTViewerContent **TViewerContent;

typedef struct TViewerContentClass_ TViewerContentClass;
typedef slim_bool (*ViewerContent_CompareURLProc)(TViewerContentClass *in_class, TURLString in_url, slim_char *in_s, slim_int in_len);
struct TViewerContentClass_ {
	TUserContentClass fBase;
	ViewerContent_CompareURLProc fCompareURL;
};

typedef struct TViewerContentTextItem_ TViewerContentTextItem;
struct TViewerContentTextItem_ {
	slim_pix fPix;
	slim_int fCharSet;
};

#define SLIM_VWRCNT_MAX_TEXT_ITEMS 4
struct iTViewerContent_{
	iTUserContent fBase;
	slim_pix fDummyRootItem;
	TURLString fRootDocURL;
	slim_int fRootDocURLCharSet;
	slim_int fNumOfTextItems;
	TViewerContentTextItem fTextItem[SLIM_VWRCNT_MAX_TEXT_ITEMS];
};

/* API */
#define TViewerContent_DataItems(self) (TUserContent_ListLength((TUserContent)(self)))
#define TViewerContent_LockDataByIndex(self,i,ol,om,of) TViewerContent_LockUnlockDataByIndex((self),(i),(ol),(om),(of),slim_true)
#define TViewerContent_UnlockDataByIndex(self,i) TViewerContent_LockUnlockDataByIndex((self),(i),slim_nil,slim_nil,slim_nil,slim_false)
#define TViewerContent_LockDataByURL(self,url,len,ol,om,of) TViewerContent_LockUnlockDataByURL((self),(url),(len),(ol),(om),(of),slim_true)
#define TViewerContent_UnlockDataByURL(self,url,len) TViewerContent_LockUnlockDataByURL((self),(url),(len),slim_nil,slim_nil,slim_nil,slim_false)

enum {
	SLIM_VWRCNT_SET_FLAG,
	SLIM_VWRCNT_GET_FLAG,
	SLIM_VWRCNT_CLEAR_FLAG
};
#define TViewerContent_SetFlag(self,i,f) TViewerContent_SetGetClearFlag((self),(i),(f),SLIM_VWRCNT_SET_FLAG)
#define TViewerContent_GetFlag(self,i) TViewerContent_SetGetClearFlag((self),(i),SLIM_FLAG_NONE,SLIM_VWRCNT_GET_FLAG)
#define TViewerContent_ClearFlag(self,i,f) TViewerContent_SetGetClearFlag((self),(i),(f),SLIM_VWRCNT_CLEAR_FLAG)
#define TViewerContent_CheckFlag(self, index, flag) (TViewerContent_GetFlag((self), (index)) & (flag))

#define TViewerContent_MIMEType(self,idx) TViewerContent_GetSetMIMEType((self),(idx),SLIM_MIME_UNKNOWN, slim_false)
#define TViewerContent_SetMIMEType(self,idx,mime) TViewerContent_GetSetMIMEType((self),(idx),(mime),slim_true)
#define TViewerContent_CharSet(self,idx) TViewerContent_GetSetCharSet((self),(idx),SLIM_CHARSET_UNKNOWN, slim_false)
#define TViewerContent_SetCharSet(self,idx,cs) TViewerContent_GetSetCharSet((self),(idx),(cs),slim_true)

enum {
	SLIM_VIEWERDATA_FONTSIZE_XXSMALL = 1,
	SLIM_VIEWERDATA_FONTSIZE_XSMALL,
	SLIM_VIEWERDATA_FONTSIZE_SMALL,
	SLIM_VIEWERDATA_FONTSIZE_MEDIUM,
	SLIM_VIEWERDATA_FONTSIZE_LARGE,
	SLIM_VIEWERDATA_FONTSIZE_XLARGE,
	SLIM_VIEWERDATA_FONTSIZE_XXLARGE
};

#define TViewerContent_Close(self) (TUserContent_Close((TUserContent)(self)))

/* Browser API */
#define TBrowser_WindowReadViewerContent(self,win,content) (TBrowser_WindowReadUserContent((self),(win),(TUserContent)(content)))

#define TBrowser_ViewerContentClass(self) (&(self)->fViewerContentClass)

SLIM_END_C_LINKAGE
#endif


