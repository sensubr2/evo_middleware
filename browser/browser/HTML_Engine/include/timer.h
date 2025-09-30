/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Multiple timer controller
*  File Name           :  timer.h
*  Author              :  Steve Taylor
*  Originated          :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   TAYLORST  $$Date:   Jun 22 2001 14:59:58  $
*
******************************************************************************/

#ifndef _TIMER_H
#define _TIMER_H

#define INVALID_TIMER_ID            (0xffff)
#define CLEAR_ALL_TIMERS_FOR_FRAME  (0xfffe)
#define MAX_TIMER_ID                (0xfffd) /* Less than MAX_USHORT we won't actually 
                                                use this value but it is the maximum 
                                                number of concurrent timers we can have */

#ifdef FEATURE_OVERLAY_APP
extern STATUS Timer_Expired(UBYTE timer_id);
#endif

extern void Timer_UpdateAll(void);
extern STATUS Timer_SetTimer(ULONG timeout_ms, void (*TimerCallbackFunction)(USHORT timer_id), 
                             BOOLEAN bRepeat, USHORT *timer_id);
extern STATUS Timer_ClearTimer(USHORT timer_id);
extern void Timer_DestroyAll(void);

extern USHORT SetJSTimeout(struct frame_t *jsframe, UBYTE *szScript, ULONG value, BOOLEAN bRepeat);
extern void ClearJSTimeout(struct frame_t *jsframe, USHORT timer_id);
extern void Timer_RemoveAllJS(void);

extern USHORT SetHTTPRefreshTimeout(struct frame_t *frame, ULONG value, UBYTE *szURL);
extern void ClearHTTPRefreshTimeout(struct frame_t *frame, USHORT timer_id);
extern void Timer_RemoveAllHTTPRefresh(void);

#endif /* _TIMER_H */
