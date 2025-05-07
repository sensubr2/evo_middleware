#ifndef __CAPPRES_HORI_SUBT_COMMON_H__
#define __CAPPRES_HORI_SUBT_COMMON_H__


#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_internal.h"

#include <stdbool.h>
#include "CWB_array.h"
#include "systemalarm.h"
#endif

#include "cappres_subt_track.h"
#include "cappres_horizontal_subt_display.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "stdbool.h"
#include "CWB_array.h"
#include "capproc_deliver.h"
#include "cappres_event_buffer.h"
#else
#include "cwb_array.h"
#endif

#include "cappres_common.h"


extern SYSTEMUTIL_THR_Mutex_t cappres_horizon_subt_reader_mutex;  /* The mutex for the display calls */

#define FRAME_WIDTH                      (720U)
#define FRAME_HEIGHT                     (576U)
#define SAFE_X 72U        /**< X margin of safe area */
#define SAFE_Y 48U        /**< Y margin of safe area */
#define SAFE_W 576U       /**< Width of safe area */
#define SAFE_H 480U       /**< Height of safe area */

/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                          EVENT MANAGER                          *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

typedef enum
{
  CAPPRES_HORI_PLAYER_EventFirstPage,
  CAPPRES_HORI_PLAYER_EventTimeoutAlarm,
  CAPPRES_HORI_PLAYER_EventDisplayTimerAlarm,
  CAPPRES_HORI_PLAYER_EventExitReaderDisaptcher,
  /* Added below events to handle subtitle pause and resume */
  CAPPRES_HORI_PLAYER_EventStopSubtitles,
  CAPPRES_HORI_PLAYER_EventStartSubtitles,
  /* Added below events to handle underflow and underflow recovery */
  CAPPRES_HORI_PLAYER_EventHandleUnderflow,
  CAPPRES_HORI_PLAYER_EventHandleUnderflowRecovery
}CAPPRES_HORI_PLAYER_EventType;

typedef void  (*CAPPRES_HORI_SUBT_Reader_OutputFunc)(void* output);

typedef struct CAPPRES_HORI_SUBT_EventManagerRec_tag
{
  CAPPRES_SUBT_TRACK_STREAM_TYPE  streamType;
  CWB_ArrayHeader                subCache [1];    /*cache to store subtitle pages waiting for the appropriate stc*/
  SYSTEMUTIL_THR_Thread_t        thread;
  bool                           isRunning;
  CAPPRES_EventBufferHandle      eventBuffer;
  SYSTEMALARM_ALARM_HANDLE       Pending_TimerId;
  void                           (*readerHandleFirstPageEvent)
                                     (void* aCallbackData);
  void                           (*readerHandleTimeOutCBEvent)
                                     (SYSTEMALARM_ALARM_HANDLE CBAlarmhandle, void* aCallbackData);
  void                           (*readerHandleTimerCBEvent)
                                     (SYSTEMALARM_ALARM_HANDLE CBAlarmhandle, void* aCallbackData);
  /* below function pointer is added to handle subtitle pause and resume */
  void                           (*readerHandlePauseResumeSubtitles)
                                     (bool is_sub_paused, void* aCallbackData);

  bool PTS_timer_active;
  bool page_timer_active;
  bool is_buffered_status_underflow;
  bool is_first_page_after_underflow_recovery;
  void *                          reader;
} CAPPRES_HORI_SUBT_EventManagerRec;

typedef CAPPRES_HORI_SUBT_EventManagerRec *CAPPRES_HORI_SUBT_EventManager;

/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                          D I S P L A Y                          *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/




 /* this callback is used to notify the start of a new horizontal_subt subtitle
  * page. 'num_bitmaps' correspond to the number of bitmaps to be displayed
  * on the page
  */
  typedef  void  (*CAPPRES_HORI_SUBT_Display_StartFunc)( void*   display,
                                                  size_t  pts_hi,
                                                  size_t  pts_lo,
                                                  int     num_bitmaps);

 /* 
  *
  */
  typedef  void  (*CAPPRES_HORI_SUBT_Display_BitmapFunc)( void*                 display,
                                                    int                   x,
                                                    int                   y,
                                                    int                   w,
                                                    int                   h,
                                                    GFX_FONT_Layout layout,
                                                    uint32_t fontColor,
                                                    uint32_t backgroundColor,
                                                    int32_t  adjustY);

 /* called when all bitmaps have been sent by the decoder to the client.
  * this can be used, for example, to send the output to the display
  * queue, or directly to the graphics layer.
  */
  typedef  void  (*CAPPRES_HORI_SUBT_Display_EndFunc)( void*   display );

  typedef  void  (*CAPPRES_HORI_SUBT_Display_StopFunc)( CAPPRES_SUBT_TRACK_Player aPlayer);

 /* this structure must be provided by the client, and describes its
  * display output to the decoder.
  */
  typedef struct CAPPRES_HORI_SUBT_DisplayRec_tag
  {
    void*                           display;
    CAPPRES_HORI_SUBT_Display_StartFunc   disp_start;
    CAPPRES_HORI_SUBT_Display_BitmapFunc  disp_bitmap;
    CAPPRES_HORI_SUBT_Display_EndFunc     disp_end;
    CAPPRES_HORI_SUBT_Display_StopFunc     disp_stop;

  } CAPPRES_HORI_SUBT_DisplayRec;

 typedef CAPPRES_HORI_SUBT_DisplayRec *CAPPRES_HORI_SUBT_Display;

SYSTEM_STATUS CAPPRES_HORI_SUBT_reader_EventManagerInit(CAPPRES_HORI_SUBT_EventManager   EventManager, CAPPRES_SUBT_TRACK_STREAM_TYPE streamType);

void CAPPRES_HORI_SUBT_EventManagerEnd( CAPPRES_HORI_SUBT_EventManager   EventManager);

void CAPPRES_HORI_SUBT_EventManagerReset(CAPPRES_HORI_SUBT_EventManager EventManager);

void CAPPRES_HORI_SUBT_reader_TimerCallback (SYSTEMALARM_ALARM_HANDLE handle, uint32_t aCallbackData);
void CAPPRES_HORI_SUBT_reader_DisplayTimeoutCallback (SYSTEMALARM_ALARM_HANDLE handle, uint32_t aCallbackData);

/* */

#endif /* __CAPPRES_HORI_SUBT_COMMON_H__ */
