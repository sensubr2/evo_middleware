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
*  File Name           : vod_stub.c
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Pretends to be a VOD implementation which doesn't exist :-)
*                      
*  Note				   : The naming convention used for parameters here does
*					     not meet the NDS coding standards, but has been agreed
*					     with DVA.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   kings  $$Date:   Aug 05 2003 14:48:22  $
*
******************************************************************************/ 

#include "ieng_cfg.h"

#include "type.h"
#include "apitype.h"

#include "api_vod.h"
#include "vod_ieng.h"
#include "vod_vod.h"

#ifdef VOD_STUBBED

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
 *  Returns       : VOD_STATUS_NOT_SUPPORTED		This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_Configure(UBYTE *nodeGroupId, UBYTE *clientId, 
						 ISO639 *currentLanguage)
{
#ifdef SPOOF_NIT
	STATUS status;
	UBYTE casId[5];
	
	status = iEng_VODGetCASystemID(casId);

    return VOD_STATUS_OK;
#else
	return VOD_STATUS_NOT_SUPPORTED;
#endif
}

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
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_StartSession(UBYTE *sessionParameters)
{
#ifdef SPOOF_NIT
    STATUS status;
    UBYTE qamMode       =3;         /* QAM64 */
    ULONG frequency     =0x3750000; /* 375MHz */
    USHORT programNumber=3;         /* 3 */
    
    status = iEng_VODSessionCreated(qamMode, frequency, programNumber);

    return VOD_STATUS_OK;

#else /* SPOOF_NIT */
	return VOD_STATUS_ERROR;
#endif /* SPOOF_NIT */
}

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
 *  Arguments     : reason		VOD_END_xxx constant - reason for stop.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_EndSession(UBYTE reason)
{
	return VOD_STATUS_ERROR;
}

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
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_GetStreamState(UBYTE *mode, ULONG *position, SHORT *speedNumerator, 
							  USHORT *speedDenominator)
{
	return VOD_STATUS_ERROR;
}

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
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_StreamPause(ULONG position)
{
	return VOD_STATUS_ERROR;
}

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
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_StreamResume(ULONG position, SHORT speedNumerator, USHORT speedDenominator)
{
	return VOD_STATUS_ERROR;
}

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
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_StreamPlay(ULONG positionStart, ULONG positionEnd, SHORT speedNumerator, 
						  USHORT speedDenominator)
{
	return VOD_STATUS_ERROR;
}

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
 *  Returns       : VOD_STATUS_ERROR	This is a stub file.
 *    
 ******************************************************************************/

VOD_STATUS VOD_StreamJump(ULONG positionPause, ULONG positionStart, SHORT speedNumerator, 
						  USHORT speedDenominator)
{
	return VOD_STATUS_ERROR;
}

#endif /* VOD_STUBBED */
