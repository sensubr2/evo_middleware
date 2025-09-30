#ifndef _WKGLUE_H_
#define _WKGLUE_H_

#include <stdbool.h>
#include "qtglue.h"

#ifdef __cplusplus
extern "C"{
#endif
/* This value will be picked from makefile, which in turn picks from defines.mk
   If no default value is set, we consider the default size to be 0 Bytes.
*/
#ifndef WEBKIT_BROWSER_PIXMAP_MEMORY_SIZE
    #define WEBKIT_BROWSER_PIXMAP_MEMORY_SIZE       (0)
#endif
typedef struct _WindowRect{
    signed short int x, y;
    unsigned short int width, height; 
}WindowRect;

char* WKGLUE_GetPlatform(void);
void WKGLUE_SetPageLoadingStatus(bool page_loading);
void  WKGLUE_GetPlatformScreenResolution(unsigned int *width, unsigned int* height);
unsigned int  WKGLUE_GetPixmapMemoryUsageCounter(void);
unsigned long WKGLUE_GetPixmapMemoryUsageSize(void);
/* Retrieve memory usage information of Qt/WebKit */
void WKGLUE_GetMemoryUsageInfo(QTGLUE_MemoryInstrumentation_t *memInfo);
/* Set Qt/WebKit memory threshold. QTGLUE_TriggerMemoryThresholdReached function will be triggered if Qt/WebKit
   memory usage is more than maxBytes bytes and last trigger happened more than triggerMilliseconds milliseconds before */
void WKGLUE_SetMemoryThreshold(unsigned int maxBytes, int triggerMilliseconds, void (*triggercallback)(unsigned int totalBytes));

/* Init and Terminate Graphics Client */
int WKGLUE_GraphicsClientInitialize(void* param, unsigned char is_overlay);
int WKGLUE_GraphicsClientTerminate(void* param, unsigned char is_overlay);

void WKGLUE_BrowserGetCurrentTime(unsigned int *sec, unsigned int *usec);
void WKGLUE_BrowserGetCurrentLocalTime(time_t *timeSec, struct tm *timeTM);
int WKGLUE_UpdateGfxLayerForOutputVideoWindow( WindowRect *outputVideoWindowArea);
int WKGLUE_UpdateGraphicsForVideoPlaneEnableStatus( bool state);

#ifdef __cplusplus
}
#endif
#endif // _WKGLUE_H_
