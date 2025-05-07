#ifndef CAPPRES_HORI_SUBT_PLAYER_H
#define CAPPRES_HORI_SUBT_PLAYER_H

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_subt_track.h"
#include "capproc_deliver.h"
#include "cappres_common.h"
#include "cappres_display.h"
#include "cappres_friend.h"
#else
#include "cappres_subt_track.h"
#include "cappres_common.h"
#include "cappres_display.h"
#include "cappres_friend.h"

#endif

/**
*@name PlayerStartParamBag params Default Values
*@{
*/
#define DEFAULT_STREAM_HANDLE 	(0)
#define DEFAULT_STREAM_TYPE		(0)
#define DEFAULT_LANGUAGE			(0)
#define DEFAULT_PIXEL_FORMAT		(GFX_PIXEL_FORMAT_CLUT8)
/** @} */

struct CAPPRES_SUBT_TRACK_PlayerTag
{

  CAPPROC_CLIENT_COOKIE             CAPPROC_ID;
  ClockValue                        stc;
  bool                              demuxStarted;
  
  void                              (*demuxSendPesCallback)( void* decoder,
	                                const unsigned char* data,uint32_t prefixlen,
	                                 size_t pts_hi, size_t pts_lo,ClockValue stc  );

  CAPPRES_SUBT_TRACK_STREAM_TYPE     enStreamType;                                             


  GFX_PixelFormat                   pixelFormat;
  CAPPRES_DISPLAY_Object            display[1];

  void                             *decoder;
  void							   *demux;

  struct _CAPPRES_DisplayPage       displayPageUnderConstruction[1];
  struct _CAPPRES_DisplayPage       displayPageCurrent [1];
};


void
CAPPRES_HORI_SUBT_DisplayStop(CAPPRES_SUBT_TRACK_Player aPlayer);

SYSTEM_STATUS CAPPRES_HORI_SUBT_CheckForFormatSupport(const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam);



#endif /* CAPPRES_HORI_SUBT_PLAYER_H */
