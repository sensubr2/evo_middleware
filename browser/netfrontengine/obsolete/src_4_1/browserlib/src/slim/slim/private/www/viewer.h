/*
  viewer.h
  Copyright(c) 1996-2006 ACCESS CO., LTD.
  All rights are reserved by ACCESS CO., LTD., whether the whole or
  part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VIEWER_H_PRIVATE
#define SLIM_WWW_VIEWER_H_PRIVATE

#include <slim/private/www/vwrparse.h>
#include <slim/private/www/vwrpmake.h>

SLIM_BEGIN_C_LINKAGE

/*
 * Data
 */


/* protected */

/* public */
#define TViewerContent_ReplaceData(self,url,ulen,mime,data,dlen,flag,i) TViewerContent_AddDataX((self),(url),(ulen),(mime),(data),(dlen),(flag),(i))

#define ViewerContent_FontSize(flag) (((flag) & SLIM_VIEWERDATA_MASK_FONTSIZE) >> SLIM_VIEWERDATA_SHIFT_FONTSIZE)

#define TViewerContent_RootDocURL(self)  ((TURLString)TMultiContent_PeekPtr((self), SLIM_OFFSETOF(iTViewerContent, fRootDocURL)))
#define TViewerContent_RootDocURLCharSet(self) (TMultiContent_PeekInt((self), SLIM_OFFSETOF(iTViewerContent, fRootDocURLCharSet)))
#define TViewerContent_TextDataItems(self) (TMultiContent_PeekInt((self), SLIM_OFFSETOF(iTViewerContent, fNumOfTextItems)))

#define iTViewerContent_Class(self) ((TViewerContentClass *)(self)->fBase.fBase.fClass)


SLIM_END_C_LINKAGE
#endif


