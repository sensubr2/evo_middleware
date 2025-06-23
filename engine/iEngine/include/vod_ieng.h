/*****************************************************************************
*  Copyright (c) 2002-2003 : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : Vod
*  File Name           : vod_ieng.h
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Header file exposing actions called by the DVA Vod
*                      : module, to notify app.
*
*					   : This file documents the externally available interface
*					   : into the iEngine required by the DSM-CC VOD Support 
*					   : Component (DVA) as specified in document DME#STA-6820
*
*  Note				   : The naming convention used for parameters here does
*					     not meet the NDS coding standards, but has been agreed
*					     with DVA.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   Aug 05 2003 14:48:28  $
*
******************************************************************************/ 

#ifndef __vod_ieng_h__
#define __vod_ieng_h__

/****************************************************************************
 *
 *  Function Name : iEng_VODSessionCreated
 *  Description   : Called by the DSM-CC VOD support component when a session 
 *					is first established. 
 *
 *					This routine is called to inform the application that the 
 *					on-demand session has been established. The tuning 
 *					information for the on-demand stream is passed to the 
 *					application.
 *
 *  Arguments     : qamMode, frequency, programNumber	MPEG tune triplet.
 *
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/

extern STATUS iEng_VODSessionCreated(UBYTE qamMode, ULONG frequency, 
									 USHORT programNumber);

/****************************************************************************
 *
 *  Function Name : iEng_VODSessionClosed
 *  Description   : Called by the DSM-CC VOD support component when a session 
 *					is closed either by request, or from the component itself.
 *
 *					This routine is called to inform the application that the 
 *					current on-demand session has been closed and cannot be 
 *					interacted with further.
 *
 *  Arguments     : None.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/
 	
extern STATUS iEng_VODSessionClosed(void);

/****************************************************************************
 *
 *  Function Name : iEng_VODSessionError
 *  Description   : Called by the DSM-CC VOD support component when a session
 *					error has occured.
 * 
 *					This routine is called to inform the application that a 
 *					session request failed.
 *
 *  Arguments     : errorCode	The status code to be returned.
 *					string		A NULL terminated string containing a description
 *								of the error in the current STB language. The 
 *								maximum length of this string is 255 bytes. The 
 *								string is copied in the execution of this function, 
 *								so any caller resources can be released when the 
 *								function returns.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/
							
extern STATUS iEng_VODSessionError(USHORT errorCode, UBYTE *string);

/****************************************************************************
 *
 *  Function Name : iEng_VODGetCASystemID
 *  Description   : Called by the VOD Engine component before a session is 
 *					created to obtain the CA System ID for the STB.
 *					The call is synchronous.
 *					
 *  Arguments     : casId	Pointer to a 5 byte buffer which will be filled.
 *							with a NULL terminated string representing the hexadecimal 
 *							encoding of the CA System ID.  
 *							The value will be placed at the beginning of the buffer.
 *  Returns       : OK		Application has fill the buffer with the requested data.	
 *					ERROR	Problem acquiring CA System ID.
 *    
 ******************************************************************************/
extern STATUS iEng_VODGetCASystemID(UBYTE* casId);

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamError
 *  Description   : Called by the DSM-CC VOD support component when a non-zero 
 *					status code is received from the VOD server.
 * 
 *					This routine is called to inform the application that a 
 *					request failed, or that an error exists with the stream.
 *
 *  Arguments     : errorCode	The status code to be returned.
 *					string		A NULL terminated string containing a description
 *								of the error in the current STB language. The 
 *								maximum length of this string is 255 bytes. The 
 *								string is copied in the execution of this function, 
 *								so any caller resources can be released when the 
 *								function returns.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/

extern STATUS iEng_VODStreamError(USHORT errorCode, UBYTE *string);

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamSpeedChange
 *  Description   : Called by the DSM-CC VOD support component when the current 
 *					stream speed has changed.
 *
 *					This routine is called when a message is received that reports 
 *					a different speed to a previous message. This might be due to 
 *					a previous request, or a  change in the stream condition 
 *					(e.g end of stream).
 *
 *  Arguments     : speedNumerator		The new speed numerator. 
 *					speedDenominator	The new speed denominator.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/

extern STATUS iEng_VODStreamSpeedChange(SHORT speedNumerator, USHORT speedDenominator);

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamPositionChange
 *  Description   : Called by the DSM-CC Vod support component when the current
 *					stream has changed position due to a 'jump'.
 *
 *					This routine is called when a message received reports a new 
 *					position to a previous message, which is not due to streaming 
 *					at the current speed. This might be due to a previous request.
 *
 *  Arguments     :	position	The new 32bit millisecond position of the stream.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/

extern STATUS iEng_VODStreamPositionChange(ULONG position);

/****************************************************************************
 *
 *  Function Name : iEng_VODStreamModeChange
 *  Description   : Called by the DSM-CC VOD support component when the current 
 *					stream mode is changed.
 *
 *					This routine is called when the stream has changed state in 
 *					the DSM-CC Basic Stream State Machine. This is likely due to 
 *					a previous request.
 *
 *  Arguments     :	mode			New state machine mode.
 *  Modifies      : Nothing.
 *  Returns       : OK			Event posted to application.
 *					ERROR		Failed to notify application.
 *    
 ******************************************************************************/

extern STATUS iEng_VODStreamModeChange(UBYTE mode);

/* ***************************************************************************
 * END OF HEADER
 ****************************************************************************/

#endif /* __vod_ieng_h__ */
