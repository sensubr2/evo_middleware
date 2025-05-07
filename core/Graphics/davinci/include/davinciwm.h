/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciWM.h,v 1.8 2005/10/12 07:42:27 dykes Exp $

*************************************************************************** */

#ifndef __daVinciWM_h__
#define __daVinciWM_h__

#include "davinciapi.h"

extern int32_t daVinciWM_StartEngine(void);
extern int32_t daVinciWM_StopEngine(void);

extern int32_t daVinciWM_DisconnectClient(void);

extern int32_t daVinciWM_GetExclusiveMode(void);

extern int32_t daVinciWM_ReleaseExclusiveMode(void);

extern int32_t daVinciWM_EnsureExclusive(void);

extern void daVinciWM_postEventToActiveWindow(DaVinciEvent *event);

extern int32_t daVinciWM_GetNextEvent(DaVinciEvent *event);

extern int32_t daVinciWM_PushStoredKeyPressEvent(uint32_t code);
extern int32_t daVinciWM_SendStoredKeyPressEvents(void);

extern int32_t daVinciWM_SetKeyRepeatPeriod(int32_t repeatPeriodMillis);

extern int32_t daVinciWM_SetEventHandler(DaVinciEventHandler evh);

extern int32_t daVinciWM_CreateWindow(char *driver, hDavinciWindow parent,
                                      int32_t x, int32_t y,
                                      int32_t w, int32_t h,
                                      uint32_t flags,
                                      hDavinciWindow *result);
extern int32_t daVinciWM_DestroyWindow(hDavinciWindow *pWindow);
extern int32_t daVinciWM_DestroyAllWindowsForClient(void);
extern int32_t daVinciWM_ShowWindow(hDavinciWindow window);
extern int32_t daVinciWM_HideWindow(hDavinciWindow window);
extern int32_t daVinciWM_MoveWindow(hDavinciWindow window, int32_t x, int32_t y,
                                    int32_t w, int32_t h);
extern int32_t daVinciWM_GetWindowPos(hDavinciWindow window, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph);
extern int32_t daVinciWM_Repaint(hDavinciWindow window);
extern int32_t daVinciWM_GetActiveWindow(hDavinciWindow *presult);
extern int32_t daVinciWM_ActivateWindow(hDavinciWindow window);
extern int32_t daVinciWM_BeginPaint(hDavinciWindow window, hDavinciCanvas *pCanvas, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph);
extern int32_t daVinciWM_EndPaint(hDavinciWindow window);
extern int32_t daVinciWM_Navigate(int32_t type, int32_t flags);
extern int32_t daVinciWM_SendKeyEvent(uint8_t type, uint8_t device_index, BOOLEAN is_cooked, BOOLEAN is_down, uint16_t code);
extern int32_t daVinciWM_NextWindow(hDavinciWindow w, hDavinciWindow *nw);

/********************************************************************
*
*  Function Name :  daVinciWM_SendEvent
*  Description   :  allows keyevents to be cascaded through all
*                   available windows in zlist
*
*  Parameters    :  IN  :   *event - event to be passed to windows
*                   IN  :   send_all_windows - pass key through all
*                           available windows
*                   OUT :   none
*  Returns       :  ERR_DAVINCI_OK
*
********************************************************************/
extern int32_t daVinciWM_SendEvent(DaVinciEvent *event, int send_all_windows);

#endif /* __daVinciWM_h__ */
