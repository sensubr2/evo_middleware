/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: XTV Media Access API (Middleware wrapper interface)

  ===========================================================================
  VSS file:    $Workfile: XTVMAAPI.h $    $Revision: 13 $
  VSS last change:    $Author: Obeneliy $    $Date: 31/08/04 9:59a $    $Modtime: 31/08/04 9:59a $
  
\*****************************************************************************/
#ifndef _XTVMA_H_
#define _XTVMA_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvtypes.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XTVMA_API_VERSION "2.1"

enum XTVMA_OFFSET_ORIGIN {                  /* Offset origin */
	XTVMA_FromStart	= 0,                    /* From Start of the recording */
	XTVMA_FromEnd	= 2                     /* From End of the recording */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS  XTVMA_Init (void);
/*!<
  \Description: Initializes the Media Access layer (including XTVFS and XTV Metadata).
  \Parameters: None.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_CreateRec (char *recName);
/*!<
  \Description: Creates new Stream recording on disk.
  \Parameters:  
		\- recName : in, Name of new recording.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_DeleteRec (char *recName);
/*!<
  \Description: Deletes Stream recording from the disk.
  \Parameters:  
		\- recName : in, Name of the recording to be deleted.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_RenameRec (char *oldRecName, char *newRecName);
/*!<
  \Description: Renames Stream recording on the disk.
  \Parameters:  
		\- oldRecName : in, Old name of recording.
		\- newRecName : in, New name of recording.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_IsRecExist (char *recName, int *recExist);
/*!<
  \Description: Checks if a recording is already exist.
  \Parameters:  
		\- recName : in,  Name of the recording to look for.
		\- recExist: out, 0 if Recording not exists, other if Recording exists.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_GetRecSize (char *recName, XI64 *recSize);
/*!<
  \Description: Returns the recording size.
  \Parameters:  
		\- recName : in,  Name of the recording.
		\- recSize : out, Recording size (in bytes).
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_GetDrvRecID (char *recName, char *drvRecID);  
/*!<
  \Description: Returns the recording identifier for the play & record drivers.
  \Parameters:  
		\- recName  : in,  Name of the recording.
		\- drvRecID : out, Driver recording ID (Full path Stream file name)
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_CutRec (char *recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
						  unsigned long *actualTimeOffset); 
/*!<
  \Description: Cuts (removes) the beginning of the recording.
                Note : 
				 1. The Cut will not be exactly in the specified offset, because it can be 
				     done only in cluster boundaries. 
				 2. The specified time offset is always related to the original recording.
                 3. If the specified offset is less than cluster size, an error will be returned.
				 4. If the specified offset is equal or more than the recording duration, an error will be returned.
  \Parameters:  
		\- recName          : in,  Name of the recording to be cut.
		\- timeOffset       : in,  Time offset (related to the origin) to cut, in milliseconds.
		\- origin           : in,  Offset relative to start of the recording, or to the end of it.
		\- actualTimeOffset : out, The actual time cut offset, in milliseconds (always related to the start 
		                            of the original recording).
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_DivideRec (char *recName, unsigned long timeOffset, enum XTVMA_OFFSET_ORIGIN origin,
						  char *newRecName,unsigned long *actualTimeOffset); 
/*!<
  \Description: Cuts the beginning of the recording, and save it in a new recording.
                Note : 
				 1. The Divide will not be exactly in the specified offset, because it can be 
				     done only in cluster boundaries. 
				 2. The specified time offset is always related to the original recording.
                 3. If the specified offset is less than cluster size, an error will be returned.
				 4. If the specified offset origin is from the end with zero offset, the recording 
				     will be renamed to the new name.
  \Parameters:  
		\- recName          : in,  Name of the recording to be divided
		\- timeOffset       : in,  Time offset (related to the origin) to divide, in milliseconds.
		\- origin           : in,  Offset relative to start of the recording, or to the end of it.
		\- newRecName       : in,  Name of the new recording to save the divided part in.
		\- actualTimeOffset : out, The actual time divided offset, in milliseconds (always related to the start 
		                            of the original recording).
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_TruncateRec (char *recName, unsigned long timeOffset, unsigned long *actualTimeOffset); 
/*!<
  \Description: Truncates the recording (i.e. delete its end). 
  \Parameters:  
		\- recName          : in,  Name of the recording to be cut.
		\- timeOffset       : in,  Time offset to truncate, in milliseconds.
		\- actualTimeOffset : out, The actual truncated time, in milliseconds.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_GetRecDuration (char *recName, unsigned long *recDuration);
/*!<
  \Description: Gets the recording duration.
  \Parameters:  
		\- recName     : in,  Name of the recording.
		\- recDuration : out, Duration of recording, in milliseconds.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_ResetRecTimeBase (char *recName);
/*!<
  \Description: Resets the time base of the specified recording. 
  \Parameters:  
		\- recName     : in,  Name of the recording.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/
XSTATUS  XTVMA_GetRecSafeTime (char *recName, unsigned long *recSafeTime);
/*!<
  \Description: Get the safe time of the specified recording, i.e. the latest time it 
                 is safe to play, afterwards data might be missing. 
  \Parameters:  
		\- recName     : in,  Name of the recording.
		\- recSafeTime : out, The safe time of the recording, in milliseconds.
  \Returns: X_OK on succeed, other on error.
\*===========================================================================*/



/*****************************************************************************\
 *****************************************************************************
  \Just for testing
\*****************************************************************************
 *****************************************************************************/

#define FRAGMENTATION_NORMAL    (XULONG)0
#define FRAGMENTATION_REQUIRED  (XULONG)1

/*===========================================================================*/
XSTATUS XTVMA_CreateTestRecordings (XULONG *num_records, XULONG *one_record_size, char *rec_name_prefix,
									XULONG fragmentation);
/*!<
  \Description: Create test recordings on the disk.
                The recordings will include only stream & extent files (without MDM files).
				1. Fragmentation :
					A. If (fragmentation == FRAGMENTATION_NEEDED) :
					   The function will create the recordings two at a time.
                       To make sure the last (odd) recording is fragmented, the function will open
					   a dummy file. In case of no space, the dummy file will be deleted, and the last 
					   recording will get the disk space.
				    B. If (fragmentation == FRAGMENTATION_NORMAL) :
					   The function will create the recording one at a time (till out of disk space).
				2. Disk space :
				   In case the disk apce is not enough to create all the requested recordings,
				   the function will use the maximum disk space available, and will return to
				   the caller how many recordings were actually created, and what is the size of
				   the last recording (recordings with size 0 will be deleted by the function, and
				   will not be taken into account).
				   Out of disk space in the middle of creating the recordings is not an error from
				    this function point of view (X_OK will be returned).

  \Parameters:
    \- num_records     : in/out, in  - Number of recordings to create.
	                             out - Number of recordings that were actually created.
	\- one_record_size : in/out, in  - The requested size of each stream file in the recording 
	                                    (in MBytes, 1M = 1024*1024 Bytes).
								 out - The size of the last recording (in MByte).
  	\- rec_name_prefix : in,     in  - The prefix of the recording name. The recording will be 
	                                    named <prefix>0, <prefix>1, ...<prefix>(n-1).
	\- fragmentation   : in,     in  - Fragmentation level (FRAGMENTATION_NEEDED or FRAGMENTATION_NORMAL).
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


#endif  /* _XTVMA_H_ */



