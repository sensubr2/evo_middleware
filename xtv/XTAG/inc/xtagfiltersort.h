/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/

#ifndef _XTAG_FILTER_SORT_H_
#define _XTAG_FILTER_SORT_H_

#include "xtag.h"


PKGFUNC XBOOL XTAG_FilterNone (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle);
PKGFUNC XBOOL XTAG_FilterDefault (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle);
PKGFUNC XBOOL XTAG_FilterMarkedDeletion (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle);
PKGFUNC XBOOL XTAG_FilterAutotagPrev (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle);
PKGFUNC int XTAG_SortNameAscending (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2);
PKGFUNC int XTAG_SortNameDecending (XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2);
PKGFUNC int XTAG_SortCreatedTime(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2);
PKGFUNC int XTAG_SortCreatedTimeReverse(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2);

PKGFUNC XSTATUS XTAG_GetSortByType (_in_ XTAG_SORT_FUNC_TYPE sort_type,
										_out_ SORTFUNC *pSort);
PKGFUNC XSTATUS XTAG_GetFilterByType (_in_ XTAG_FILTER_FUNC_TYPE sort_type,
										_out_ FILTERFUNC *pSort);
PKGFUNC int XTAG_SortNone(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle1, XTAG_TAG_HANDLE tag_handle2);

PKGFUNC	XBOOL	XTAG_FilterAutotag(XTAG_VIEW_HANDLE tag_list_handle, XTAG_TAG_HANDLE tag_handle);

#endif //_XTAG_FILTER_SORT_H_

