#ifndef __CAPPRES_MAGAZINE_FRIEND_H_
#define __CAPPRES_MAGAZINE_FRIEND_H_

#include "cappres_magazine_driver.h"
#include "cappres_magazine.h"
#include "tlt_idp.h"

typedef struct IDP_Player_Tag_*   IDP_Player;

typedef struct CAPPRES_MAGAZINE_Player_Tag_
{
  GFX_PixelFormat                   pixelFormat;
  CAPPRES_MAGAZINE_DISPLAY_Object   display[1];
  CAPPRES_TTX_Driver                driver;
  IDP_Player                        idpPlayer; /*contains all fields needed by idp main*/
  SYSTEMUTIL_THR_Thread_t           thread;
  bool                              isRunning;
}CAPPRES_MAGAZINE_Player_Tag;



/* The palette stores color entries in ARGB format.
 * see table 30 of the specification for details
 */

#ifdef MH_CORE_4_0_TTXT
/* increased the number of color to 10 since duplicate index for the zeroth color is added */ 
#define   NB_COLORS    10
#else
#define   NB_COLORS    9
#endif
extern  const uint8_t  cappres_magazine_palette [4*NB_COLORS];


/******************************************************************************/
/*****************************private functions********************************/
/******************************************************************************/
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandle_p(uint32_t  aStreamHandle,GFX_PixelFormat  aPixelFormat,CAPPRES_MAGAZINE_DISPLAY_Object *aDisplay,CAPPRES_MAGAZINE_Player  *aPlayer);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_StartWithStreamHandleInitialPage_p( uint32_t aStreamHandle,GFX_PixelFormat  aPixelFormat,CAPPRES_MAGAZINE_DISPLAY_Object  *aDisplay,int32_t aPageNumber,int32_t aMagNumber,CAPPRES_MAGAZINE_Player *aPlayer);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_StartInSubtitleModeWithStreamHandle_p(uint32_t  aStreamHandle,GFX_PixelFormat aPixelFormat,CAPPRES_MAGAZINE_DISPLAY_Object *aDisplay,int32_t aPageNumber,int32_t aMagNumber,CAPPRES_MAGAZINE_Player *aPlayer);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_Start_p(GFX_PixelFormat  aPixelFormat,CAPPRES_MAGAZINE_DISPLAY_Object   *aDisplay,CAPPRES_MAGAZINE_Player  *aPlayer);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_StartInSubtitleMode_p(GFX_PixelFormat aPixelFormat,CAPPRES_MAGAZINE_DISPLAY_Object *aDisplay,int32_t  aPageNumber,int32_t aMagNumber,CAPPRES_MAGAZINE_Player  *aPlayer);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_Stop_p(CAPPRES_MAGAZINE_Player  aPlayer);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_SendPES_p(CAPPRES_MAGAZINE_Player  aPlayer,uint8_t*  aPes,uint8_t* aPesLimit,ClockValue  aCurrent_STC);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_SelectPage_p(CAPPRES_MAGAZINE_Player  aPlayer,int32_t  aPage);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_SelectMagazineAndPage_p(CAPPRES_MAGAZINE_Player  aPlayer,int32_t  aPageNumber,int32_t  aMagNumber);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_ActivateDisplay_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_NavigatePage_p(CAPPRES_MAGAZINE_Player  aPlayer,CAPPRES_MAGAZINE_Navigation   aNav);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_SetRolling_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_SetConceal_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_SetTransparentBackground_p(CAPPRES_MAGAZINE_Player  aPlayer,bool   aFlag);
extern SYSTEM_STATUS CAPPRES_MAGAZINE_PLAYER_DisplayPageNum_p(CAPPRES_MAGAZINE_Player  aPlayer,const char * aPageNum);

#ifdef MH_CORE_4_0_TTXT
extern SYSTEM_STATUS ClearOSDAndDrawCurrentPage(CAPPRES_MAGAZINE_Player  aPlayer );
extern CAPPRES_MAGAZINE_Player GetMagazinePlayer( void );
extern  void    Ttxt_Select_page            (CAPPRES_MAGAZINE_Player cappres_magazine_player, ULONG event);
#endif

#endif /*__CAPPRES_MAGAZINE_FRIEND_H_*/

