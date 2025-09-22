/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	XtvLite High level Interface

 	Created by Itzik Costa Nov 2005
  
\*****************************************************************************/
#ifndef _RBTEST_H_
#define _RBTEST_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#include "xtvtypes.h"
#include "xtvmaapi.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* Descriptor containing the set of SCIDs/PIDs for a Record/Playback session */
/*typedef struct _xh_program_descriptor
{
	XUSHORT	numPids;
	XL_PID	pidList[XL_MAX_PIDS];
	XULONG	isScrambled;
	XULONG	isAppend;
} XH_PROGRAM_DESCRIPTOR;
*/
/* Seek modes */
/*typedef enum xh_seek_mode
{
	XH_SEEK_ABSOLUTE,
	XH_SEEK_FORWARD,
	XH_SEEK_BACKWARD
} XH_SEEK_MODE;
*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XRB_CutStart(XCHAR *recordDirName, XULONG timeOffset, enum XTVMA_OFFSET_ORIGIN origin, XULONG *actualTimeOffset); /*!<
  		
  \Description: Cuts (removes) the beginning of the recording.
                Note : 
				 1. The Cut will not be exactly in the specified offset, because it can be 
				     done only in cluster boundaries. 
				 2. The specified time offset is always related to the original recording.
                 3. If the specified offset is less than cluster size, an error will be returned.
				 4. If the specified offset is equal or more than the recording duration, an error will be returned.
  \Parameters:  
		\- recordDirName    : in,  Name of the recording to be cut. The directory of the file to cut - on NDS Core MW the XTVFS assume that the file name is stream.STR
		\- timeOffset       : in,  Time offset (related to the origin) to cut, in milliseconds.
		\- origin           : in,  Offset relative to start of the recording, or to the end of it.
		\- actualTimeOffset : out, The actual time cut offset, in milliseconds (always related to the start 
		                            of the original recording).


  \Returns:
 		X_OK if ok, other if error
\*===========================================================================*/

XSTATUS XRB_DivideStart(XCHAR *recordDirName, XULONG timeOffset, enum XTVMA_OFFSET_ORIGIN origin, XCHAR *newRecordDirName, XULONG *actualTimeOffset); /*!<
  		
 \Description: Cuts the beginning of the recording, and save it in a new recording.
                Note : 
				 1. The Divide will not be exactly in the specified offset, because it can be 
				     done only in cluster boundaries. 
				 2. The specified time offset is always related to the original recording.
                 3. If the specified offset is less than cluster size, an error will be returned.
				 4. If the specified offset origin is from the end with zero offset, the recording 
				     will be renamed to the new name.
  \Parameters:  
		\- recordDirName          : in,  Name of the recording to be divided - on NDS Core MW the XTVFS assume that the oririnal file name is DirName/stream.STR
		\- timeOffset       : in,  Time offset (related to the origin) to divide, in milliseconds.
		\- origin           : in,  Offset relative to start of the recording, or to the end of it.
		\- newRecordDirName       : in,  Name of the new recording to save the divided part in.
		\- actualTimeOffset : out, The actual time divided offset, in milliseconds (always related to the start 
		                            of the original recording).
  \Returns: X_OK on succeed, other on error.

\*===========================================================================*/

XSTATUS  XRB_ResetRecTimeBase (XCHAR *recordDirName);
/*
  \Description: Resets the time base of the specified recording. 
  \Parameters:  
		\- recordDirName     : in,  Name of the recording.
  \Returns: X_OK on succeed, other on error.
*/
/*===========================================================================*/
XSTATUS XRB_GetDuration(XCHAR *recordDirName, XULONG *actualTimeOffset); /*!<
  \Description: Gets the recording duration.
  \Parameters:  
		\- recName     : in,  Name of the recording.
		\- recDuration : out, Duration of recording, in milliseconds.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/

XSTATUS XRB_DivideTo2(XCHAR *recordDirName, XULONG timeOffset, enum XTVMA_OFFSET_ORIGIN origin, XCHAR *newRecordDirName, XULONG *actualTimeOffset); /*!<
  		
 \Description: Cuts the beginning of the recording, and save it in a new recording.
                Note : 
				 1. The Divide will not be exactly in the specified offset, because it can be 
				     done only in cluster boundaries. 
				 2. The specified time offset is always related to the original recording.
                 3. If the specified offset is less than cluster size, an error will be returned.
				 4. If the specified offset origin is from the end with zero offset, the recording 
				     will be renamed to the new name.
  \Parameters:  
		\- recordDirName          : in,  Name of the recording to be divided - on NDS Core MW the XTVFS assume that the oririnal file name is DirName/stream.STR
		\- timeOffset       : in,  Time offset (related to the origin) to divide, in milliseconds.
		\- origin           : in,  Offset relative to start of the recording, or to the end of it.
		\- newRecordDirName       : in,  Name of the new recording to save the divided part in.
		\- actualTimeOffset : out, The actual time divided offset, in milliseconds (always related to the start 
		                            of the original recording).
  \Returns: X_OK on succeed, other on error.

===========================================================================*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* RBTEST_H */

