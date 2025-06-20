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
*  Task/Module Name    :  Browser Library Interface Header File
*  File Name           :  brow_lib.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   wilsonj  $$Date:   Apr 17 2003 16:24:54  $
*
******************************************************************************/

#ifndef _BROWSE_LIB_H
#define _BROWSE_LIB_H

typedef struct _browser_trigger {
   UBYTE *szURL;
   UBYTE triggerType;
} BROWSER_TRIGGER;

typedef STATUS (*BROWSER_MODIFY_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
							 UBYTE *pTextBufOut,
							 USHORT usStringOutLen,
							 BOOLEAN bRightToLeftText);

/****************************************/
/* Browser Library Error Codes:			*/
/****************************************/

#define ERROR_NONE					    (USHORT)(0)
#define ERROR_UNKNOWN                   (USHORT)(1)
#define ERROR_NO_MEMORY_LEFT            (USHORT)(2)
#define ERROR_JAVASCRIPT                (USHORT)(3)
#define ERROR_FILE_NOT_FOUND            (USHORT)(4)
#define ERROR_FILE_OPEN_ERROR		    (USHORT)(5)
#define ERROR_HTML_TAG_ERROR		    (USHORT)(6)
#define ERROR_HTTP_BAD_REQUEST          (USHORT)(7)
#define ERROR_HTTP_ACCESS_FORBIDDEN     (USHORT)(8)
#define ERROR_HTTP_CONTENT_NOT_FOUND    (USHORT)(9)
#define ERROR_HTTP_CONTENT_GONE         (USHORT)(10)
#define ERROR_HTTP_SERVER_ERROR         (USHORT)(11)
#define ERROR_APPLICATION_SIGNATURE		(USHORT)(12)

#define MAX_BROWSER_ERROR               (ERROR_APPLICATION_SIGNATURE)

/****************************************/
/* Browser Library Interface Functions: */
/****************************************/

/*****************************************************************************
*
* Function Name :   Browser_Initialise
* Description   :   Initialise the Browser (call on Application Startup)
*
*
* Parameters    :   None
*
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to initialise
*
*****************************************************************************/
extern STATUS Browser_Initialise(void);

/*****************************************************************************
*
* Function Name :   Browser_Shutdown
* Description   :   Shutdown the Browser (FP key press)
*
*
* Parameters    :   None
*
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to shutdown
*
*****************************************************************************/
extern STATUS Browser_Shutdown( void );

/*****************************************************************************
*
* Function Name :   Browser_Show
* Description   :   Called to show the Browser
*                   If area_tag is of type FG_AND_BG_PAGE, then Anim GIFs will work etc.
*
* Parameters    :   szHomePageURL:              Start/Homepage URL
*                   area tag:                   Screen area tag
*                   offscreen_area tag:         Offscreen area tag (for anim GIFs, or NULL)
*                   ExitCallbackFunction:       Exit Callback function (or NULL) - called when the browser wants to exit
*                                               Exit Callback function must return OK if it handles the callback - ERROR otherwise
*					protect_still_plane         If set the browser must not load new backgound images onto the still plane
*					video_shown					Whether video is currently being shown (i.e. not hidden)
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to show
*
*****************************************************************************/
extern STATUS Browser_Show(UBYTE *szHomePageURL,
                         TAG area_tag,
                         TAG offscreen_area_tag,
                         STATUS (*ExitCallbackFunction)(void),
						 BOOLEAN protect_still_plane,
						 BOOLEAN video_shown);

/*****************************************************************************
*
* Function Name :   Browser_CanExit
* Description   :   Returns whether the Browser can safely be exited (i.e. before calling Browser_Hide)
*                   (This is probably a temp fix until browser shutdown is sorted out)
*
* Parameters    :   None
* Changes       :
* Returns       :   TRUE if the browser can exit, FALSE otherwise
*
*****************************************************************************/
extern BOOLEAN Browser_CanExit(void);

/*****************************************************************************
*
* Function Name :   Browser_IsIdle
* Description   :   Determine if the Browser is idle, i.e. in a state where it is safe
*                   to stop, accept a new URL, etc.
*
* Parameters    :   None
* Changes       :
* Returns       :   TRUE if the browser is idle, FALSE otherwise
*
*****************************************************************************/
extern BOOLEAN Browser_IsIdle(void);

/*****************************************************************************
*
* Function Name :   Browser_Hide
* Description   :   Called to hide the Browser
*
*
* Parameters    :   None
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to hide
*
*****************************************************************************/
extern STATUS Browser_Hide(void);

/*****************************************************************************
*
* Function Name :   Browser_ReDraw
* Description   :   Called to redraw the Browser screen (e.g. after change of line standard)
*
*
* Parameters    :
*                   area tag:                   Screen area tag
*                   offscreen_area tag:         Offscreen area tag (for anim GIFs, or NULL)
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to redraw the screen
*
*****************************************************************************/
extern STATUS Browser_ReDraw(TAG area_tag, TAG offscreen_area);

/*****************************************************************************
*
* Function Name :   Browser_RegisterFont
* Description   :   Register a font with the browser
*
*
* Parameters    :   font_tag:           Pointer to font_tag (required to unregister the font later)
*                   point_size:         If bitmap font, then pointsize; otherwise zero (scaleable)
*                   font_face_name:     Font name - ignored for Truedoc
*                   bAutoUnregister:    Whether the browser should automatically free font
*                                       resources when all handles to it are freed (e.g. downloaded font)
*					charset:		    Which Core charset the font best fits (e.g. CHARSET_UNICODE)
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
extern STATUS Browser_RegisterFont(TAG *font_tag, UBYTE point_size, CORE_FONT *font,
								   UBYTE *font_face_name, BOOLEAN bAutoUnregister, UBYTE charset);

/*****************************************************************************
*
* Function Name :   Browser_UnregisterFont
* Description   :   Unregister a font with the browser
*
*
* Parameters    :   font_tag: The tag which Browser_RegisterFont returned
* Changes       :
* Returns       :
*
*****************************************************************************/
extern STATUS Browser_UnregisterFont(TAG font_tag);

/*****************************************************************************
*
* Function Name :   Browser_RegisterTextModifierFn
* Description   :   Register a text modifier function with the browser
*
* Parameters    :   charset: API character set (e.g. CHARSET_UNICODE)
*					bPostWordWrap: TRUE = modify after wordwrap, FALSE = modify before wordwrap
*					ModifyTextBufferFn: function to perform text modification
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
extern STATUS Browser_RegisterTextModifierFn(	UBYTE charset,
												BOOLEAN bPostWordWrap,
												BROWSER_MODIFY_TEXT_BUFFER_FN ModifyTextBufferFn);

/*****************************************************************************
*
* Function Name :   Browser_SecondTick
* Description   :   The owner application should call this every second, so
*                   the browser library can service timers and triggers
*                   (if multiple timers are implemented, this becomes obselete)
*
* Parameters    :   None
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
extern STATUS Browser_SecondTick(ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   Browser_HandleTriggerEvent
* Description   :   The owner application should call this on EV_OFS_TRIGGER events
*                   to allow the browser library to add a new trigger.
*
* Parameters    :   Standard event parameters
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
extern STATUS Browser_HandleTriggerEvent(ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   Browser_SetISO639Language
* Description   :   The owner application should call this to inform the Browser which
*                   ISO639 language code describes the current application language (e.g. "eng", "chi")
*                   The default is English.
*
* Parameters    :   Pointer to ISO639 language struct
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
extern STATUS Browser_SetISO639Language(ISO639 *iso639_language);

/*****************************************************************************
*
* Function Name :   Browser_GetVersion
* Description   :   Returns a string detailing the Browser library version
*
* Parameters    :   None
* Changes       :
* Returns       :   Version string
*
*****************************************************************************/
extern char *Browser_GetVersion(void);

/*****************************************************************************
*
* Function Name :   Browser_ConfigureHourGlass
* Description   :   Configure (or disable) the hourglass loading indicator
*
* Note			:	The browser will default to using an internal hourglass bitmap, at top-left,
*					with 4 second timeout if this function is not called.
*
*                   ======================= NOTE ========================
*                   This is a legacy interface and should not be used for new applications.
*                   Use APPMGRConfigureHourGlass() instead. The pointer to the bitmap must be static,
*                   i.e. the EPG will never change or free the memory.
*
* Parameters    :   num_secs_before_show:       Number of seconds to wait during loading before showing hourglass
*                   pbmHourGlass:               Hourglass bitmap image (or NULL to revert to default hour glass)
*                   x_pos:						X coordinate of top-left of displayed hourglass
*                   y_pos:						Y coordinate of top-left of displayed hourglass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
extern STATUS Browser_ConfigureHourGlass(UBYTE num_secs_before_show,
									     const UBYTE *pubHourGlassBitmap,
										 USHORT x_pos,
										 USHORT y_pos);

/*****************************************************************************
*
* Function Name : Browser_GetATVEFStartupURL
* Description   : Called when the Browser is hidden and an ATVEF trigger is
*                 received.  Determinies whether the Browser needs to be
*                 started with the URL associated with the trigger.  If so,
*                 the URL and any expiry date that applies to the trigger
*                 will be passed back to the caller.
*
* Parameters    : payload    - ATVEF trigger payload (PL_OFS_ATVEF_TRIGGER)
*                 urlBuffer  - buffer to store URL
*                 bufferSize - size of buffer
*                 expiry     - pointer to NDS_TIME structure to store any
*                              expiry date
* Changes       :
* Returns       : STATUS - OK if the Browser should be started with the URL
*                          provided; ERROR otherwise
*
*****************************************************************************/
extern STATUS Browser_GetATVEFStartupURL(void *payload, UBYTE *urlBuffer,
                                         USHORT urlBufferSize, NDS_TIME *expiry);



/*****************************************************************************
*
* Function Name : Browser_StoreReturnPathConfig( IP_NETWK_IFACE *config )
* Description   : THIS FUNCTION HAS BEEN DEPRECATED. WE USED TO STORE A COPY
*				  OF RETURN PATH CONFIGURATION SO WE COULD MODIFY PORTIONS
*				  OF IT WITHIN THE JSMODEM OBJECT. NEW CORE APIS USED IN THE
*				  JAVASCRIPT OBJECT MAKE THIS STORAGE REDUNDANT.
*
* Returns       : OK (does nothing)
*
*****************************************************************************/
extern STATUS Browser_StoreReturnPathConfig(IP_NETWK_IFACE *config);

/*****************************************************************************
*
* Function Name : Browser_RetrieveReturnPathConfig( IP_NETWK_IFACE *config )
* Description   : THIS FUNCTION HAS BEEN DEPRECATED. WE USED TO STORE A COPY
*				  OF RETURN PATH CONFIGURATION SO WE COULD MODIFY PORTIONS
*				  OF IT WITHIN THE JSMODEM OBJECT. NEW CORE APIS USED IN THE
*				  JAVASCRIPT OBJECT MAKE THIS STORAGE REDUNDANT.
*
* Returns       : ERROR - you shouldn't be calling this anymore :-)
*
*****************************************************************************/
extern STATUS Browser_RetrieveReturnPathConfig(IP_NETWK_IFACE *config);

/*****************************************************************************
*
* Function Name : Browser_GetErrorState(void)
* Description   : Returns last known Browser error state
*
* Returns       : Error Status as define in this API header. ERROR_NONE=no error
*
*****************************************************************************/

extern USHORT Browser_GetErrorState(void);

#endif /* _BROWSE_LIB_H */
