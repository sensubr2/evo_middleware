#ifndef CAPPRES_DISPLAY_H
#define CAPPRES_DISPLAY_H

/* Copyright © 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_friend.h"
#include "CWB_array.h"
#include "systemalarm.h"
#else
#include "cappres_friend.h"
#include "cwb_array.h"
#endif

#if 0
extern SYSTEMUTIL_THR_Mutex_t      cappres_display_mutex;   /* The mutex for the display calls */
/*---------------------------------------------------------------------------*/
typedef struct CAPPRES_PlayerTag *CAPPRES_Player;
#endif


typedef struct _CAPPRES_DisplayClut
{
  Int32  nbEntries;
  union
  {
    Card8             toClut8  [1];
    Card16            toArgb16 [1];
    Card32            toArgb32 [1];
  } clut;

}  *CAPPRES_DisplayClut;

typedef struct _CAPPRES_DisplayBitmap
{
  Int32                      x;
  Int32                      y;
  Card16                     w;
  Card16                     h;
 /* WIN_SYS_Bitmap            *bmpdesc;  */
  Int32                      *data;
  Int32                      nbBytePerLine;

}  *CAPPRES_DisplayBitmap;

typedef struct _CAPPRES_DisplayPage
{
  Int64           pts;
  CWB_ArrayHeader clutArray   [1];
  /*CWB_ArrayHeader bitmapArray [1];*/
  Int32           timeout;
  void*           clientPage;

}  *CAPPRES_DisplayPage;


#if 0
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_DisplayStart(CAPPRES_Player  aPlayer);

void
CAPPRES_DisplayStop(CAPPRES_Player   aPlayer);


int
CAPPRES_DisplayPageGetInsertionIndex(CWB_ArrayId aPageArray, Int64 aPts);
/*---------------------------------------------------------------------------*/
int
CAPPRES_BitmapPageGetInsertionIndex(CWB_ArrayId aPageArray, int16_t x, int16_t y);
/*---------------------------------------------------------------------------*/

void
CAPPRES_DisplayPageClear(CAPPRES_Player aPlayer ,CAPPRES_DisplayPage aPage );


/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_DisplayPageDisplay( CAPPRES_Player aPlayer , CAPPRES_DisplayPage aPage );
/*---------------------------------------------------------------------------*/
void
CAPPRES_DisplayPageClutsDestroy(CAPPRES_DisplayPage aPage);

void
CAPPRES_DisplayPageBitmapsDestroy(CAPPRES_Player  aPlayer ,CAPPRES_DisplayPage aPage );

void
CAPPRES_DisplayTimerCallback (SYSTEMALARM_ALARM_HANDLE handle,uint32_t aCallbackData);
#endif

#endif /* CAPPRES_DISPLAY_H */
