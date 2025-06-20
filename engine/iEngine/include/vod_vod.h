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
*  File Name           : vod_vod.h
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Header file exposing actions called on the DVA Vod
*                      : module.
*
*					   : This file documents the externally available interface
*					   : into the DSM-CC VOD Support Component (DVA) as specified
*				       : in document DME#STA-6820
*
*  Note				   : The naming convention used for parameters here does
*					     not meet the NDS coding standards, but has been agreed
*					     with DVA.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   May 16 2003 14:13:54  $
*
******************************************************************************/ 

#ifndef __vod_vod_h__
#define __vod_vod_h__

/* ***************************************************************************
 * 
 * CONSTANTS
 *
 ****************************************************************************/

/* endsession reason codes - also mapped into api_vod.h */
#define VOD_END_TUNING_ERROR		(0x01)	/* tuning error. */
#define VOD_END_TRICK_MODE_ERROR	(0x02)	/* Trick Mode connection error. */
#define VOD_END_POSITION_ERROR		(0x03)	/* invalid position error. */
#define VOD_END_USER				(0x04)	/* user request. */
#define VOD_END_APP_EXIT			(0x05)	/* settop request (i.e. app suspend or quit request). */
#define VOD_END_UNKNOWN				(0x10)	/* undefined error. */

/* Internal Status codes returned by the DVA VOD_xxx calls. They can also
   be passed to the API as part of an EV_VOD_ON_INTERNAL_ERROR message. */

#define		VOD_STATUS_OK					(0x0000)
#define		VOD_STATUS_INVALID_PARAMETER	(0x0001)
#define		VOD_STATUS_ERROR				(0x0002)
#define		VOD_STATUS_NOT_SUPPORTED		(0x0003)
#define		VOD_STATUS_NOT_CONFIGURED		(0x0004)
#define		VOD_STATUS_NOT_ACTIVE			(0x0005)

/* DVAVOD Special position flags */

#define		VOD_POSITION_NOW				(0x80000000)
#define		VOD_POSITION_END				(0x7FFFFFFF)

/* DVAVOD stream mode flags */

#define		VOD_OPEN						(0x00)
#define		VOD_PAUSE						(0x01)
#define		VOD_SEARCH_TRANSPORT			(0x02)
#define		VOD_TRANSPORT					(0x03)
#define		VOD_TRANSPORT_PAUSE				(0x04)
#define		VOD_SEARCH_TRANSPORT_PAUSE		(0x05)
#define		VOD_PAUSE_SEARCH_TRANSPORT		(0x06)
#define		VOD_END_OF_STREAM				(0x07)

/****************************************************************************
 *
 *  Function Name : VOD_Configure
 *  Description   : Called by the application to set the default parameters 
 *					for network communication.
 *
 *					If VOD support is not available the status code 
 *					VOD_STATUS_NOT_SUPPORTED shall be returned, and any other 
 *					call to the BOD engine, shall return VOD_STATUS_ERROR.
 *
 *					When this routine is called, the DSM-CC VOD Support component 
 *					should store the data for use in further communications with 
 *					the network components. 
 *
 *  Arguments     : nodeGroupId		NULL terminated string containing the 
 *                                  node group ID used by the STB.
 *                  clientId		NULL terminated string containing the 
 *                                  unique STB client id - currently SmartCard 
 *                                  ID.
 *                  currentLanguage	Three byte array containing the ISO 
 *                                  language id currently in use.
 *  Modifies      : Nothing.
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_INVALID_PARAMETER	Bad parameter supplied to call.
 *					VOD_STATUS_ERROR				Generic error - such as session
 *													already active.
 *					VOD_STATUS_NOT_SUPPORTED		Video On Demand is not supported.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_Configure(UBYTE *nodeGroupId, UBYTE *clientId, 
								ISO639 *currentLanguage);

/****************************************************************************
 *
 *  Function Name : VOD_StartSession
 *  Description   : Called by the application to request setup of a VOD session.
 *
 *					This routine is called to get the DSM-CC VOD Support 
 *					component to start communications with the network to 
 *					establish a VOD session. This should be preceeded by a call 
 *					to VOD_Configure().
 *
 *  Arguments     : sessionParameters	A NULL terminated string of configuration 
 *										parameters (meaning to be defined). Where
 *										each parameter is seperated by a '#' 
 *										character.
 *  Modifies      : Nothing.
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_CONFIGURED		VOD has not been configured.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_StartSession(UBYTE *sessionParameters);

/****************************************************************************
 *
 *  Function Name : VOD_EndSession
 *  Description   : Called by the application to request that an active VOD 
 *                  session be closed.
 *
 *					This routine is called to get the DSM-CC VOD Support component 
 *					to end an on-demand session. The calling of this function is 
 *					optional and a configurable timeout shall also close a session. 
 *					Note that only one on-demand session can be active at a time 
 *					and so there are no parameters required on this call.
 *
 *  Arguments     : reason		VOD_END_xxx constant.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_ACTIVE			There is not VOD session running.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_EndSession(UBYTE reason);

/****************************************************************************
 *
 *  Function Name : VOD_GetStreamState
 *  Description   : Called by the application to get the current state of a 
 *                  running stream.
 *
 *                  This routine is called to get the current state of the 
 *                  stream according to the DSM-CC basic streaming state machine.
 *
 *  Arguments     : mode			Pointer to return result. Will receive the 
 *                                  current stream mode as defined by the VOD_xxx 
 *                                  constants.
 *					position		Pointer to return result. Will receive the 
 *									current stream position.
 *					speedNumerator	Pointer to return result. Will receive the 
 *									currentstream speed numerator.
 *					speedDenominator	Pointer to return result. Will receive 
 *										the current stream speed denominator.
 *  Modifies      : Contents of mode,
 *					Contents of position,
 *					Contents of speedNumerator,
 *					Contents of speedDenominator.
 *
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_ACTIVE			There is not VOD session running.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_GetStreamState(UBYTE *mode, ULONG *position, SHORT *speedNumerator, 
									 USHORT *speedDenominator);

/****************************************************************************
 *
 *  Function Name : VOD_StreamPause
 *  Description   : Called by the application to pause a stream at a given 
 *					point.
 *
 *					This routine causes the stream to be paused at the given 
 *					position.
 *
 *  Arguments     : position		A 32 bit value in milliseconds, where the 
 *									stream will be halted.
 *  Modifies      : Nothing.
 *
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_ACTIVE			There is not VOD session running.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_StreamPause(ULONG position);

/****************************************************************************
 *
 *  Function Name : VOD_StreamResume
 *  Description   : Called by the application to commence playback of a stream.
 *
 *					This routine causes the stream to be played back at the given 
 *					speed and direction from a given position.
 *
 *  Arguments     : position			A 32 bit value in millseconds from where 
 *										playback will start.
 *					speedNumerator		A 16 bit signed value that represents the 
 *										direction of playback (+ve), and the speed
 *										numerator.
 *					speedDenominator	A 16 bit unsigned value that represents the
 *										denominator of the speed. The value 0 (zero)
 *										is illegal here.
 *  Modifies      : Nothing.
 *
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_ACTIVE			There is not VOD session running.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_StreamResume(ULONG position, SHORT speedNumerator, 
								   USHORT speedDenominator);

/****************************************************************************
 *
 *  Function Name : VOD_StreamPlay
 *  Description   : Called by the application to control the playback of a stream.
 *
 *					This routine causes the stream to be played back from a given 
 *					position, until another given position is reached. The speed 
 *					and direction of the playback are also specified.
 *
 *  Arguments     : positionStart		A 32 bit value in millseconds from where 
 *										playback will start.
 *					positionPause		A 32 bit value in milliseconds where the
 *										stream shall pause.
 *					speedNumerator		A 16 bit signed value that represents the 
 *										direction of playback (+ve), and the speed
 *										numerator.
 *					speedDenominator	A 16 bit unsigned value that represents the
 *										denominator of the speed. The value 0 (zero)
 *										is illegal here.
 *  Modifies      : Nothing.
 *
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_ACTIVE			There is not VOD session running.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_StreamPlay(ULONG positionStart, ULONG positionEnd, 
								 SHORT speedNumerator, USHORT speedDenominator);

/****************************************************************************
 *
 *  Function Name : VOD_StreamPlay
 *  Description   : Called by the application to control the playback of a stream.
 *
 *					This routine causes the stream to pause at a given position and
 *					playback to resume at another point.
 *
 *  Arguments     : positionPause		A 32 bit value in milliseconds where the
 *										stream shall pause.
 *					positionStart		A 32 bit value in millseconds from where 
 *										playback will start.
 *					speedNumerator		A 16 bit signed value that represents the 
 *										direction of playback (+ve), and the speed
 *										numerator.
 *					speedDenominator	A 16 bit unsigned value that represents the
 *										denominator of the speed. The value 0 (zero)
 *										is illegal here.
 *  Modifies      : Nothing.
 *
 *  Returns       : VOD_STATUS_OK					Everything is cool.
 *					VOD_STATUS_NOT_ACTIVE			There is not VOD session running.
 *					VOD_STATUS_ERROR				Generic Error occured.
 *    
 ******************************************************************************/

extern VOD_STATUS VOD_StreamJump(ULONG positionPause, ULONG positionStart, 
								 SHORT speedNumerator, USHORT speedDenominator);

/* ***************************************************************************
 * END OF HEADER
 ****************************************************************************/

#endif /* __vod_api_h__ */
