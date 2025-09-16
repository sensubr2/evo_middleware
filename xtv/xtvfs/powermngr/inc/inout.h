/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			InOut.h
  Author:		Semion Zak, Ofer Ben-Eliyahu

  Description:  XTVFS API In & Out managers.

  ===========================================================================
  VSS file:    $Workfile: inout.h $    $Revision: 8 $
  VSS last change:    $Author: Obeneliy $    $Date: 15/03/04 12:35 $    $Modtime: 15/03/04 12:35 $
  
\*****************************************************************************/

#ifndef H_IN_OUT
#define H_IN_OUT

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define POWER_CHECK_NEEDED      1
#define POWER_CHECK_NOT_NEEDED  0

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void InOutStart(void);
/*!<
  \Description: Initialize the In/Out managers.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
#define In(ppartno) FTIME_ =  XtvCurrentTime(); status = InFunc(ppartno,POWER_CHECK_NEEDED); if(status) {return status;}
#define In_NoPowerCheck(ppartno) FTIME_ =  XtvCurrentTime(); status = InFunc(ppartno,POWER_CHECK_NOT_NEEDED); if(status){ return status;}
XTVFSSTATUS InFunc(int ppartno,int powerCheckNeeded);
/*!<
  \Description: Get Into XTVFS API function.
  \Parameters:  
    \- ppartno           : in, ppart number.
	\- powerCheckNeeded  : in, Indicates whether the disk power state should be checked or not.
  \Returns: XTVFS_SUCCEED on success, other on error.
\*===========================================================================*/
void Out(int ppartno,char *FNAME_ , unsigned long FTIME_);
/*!<
  \Description: Getting Out from XTVFS API function.
  \Parameters:  
    \- ppartno : in, ppart number.
	\- FNAME_  : in, The function name.
	\- FTIME_  : in, The In refference time.
  \Returns: None.
\*===========================================================================*/


/*!<
  \Description: Getting Out from XTVFS API function, with optional flush
  \Parameters:  
    \- ppartno : in, ppart number.
	\- FNAME_  : in, The function name.
	\- FTIME_  : in, The In refference time.
	\- flush   : in, TRUE if flush is desired, FALSE otherwise.
  \Returns: None.
\*===========================================================================*/
void OutOptionalFlush(int ppartno,char* FNAME_, unsigned long FTIME_, int flush);

int GetInCount(int ppartno);
/*!<
  \Description: Returns the number of processes that are in the middle of XTVFS API functions execution
                 (Executed In but not yet Out).
  \Parameters:  
    \- ppartno : in: physical partition number.
  \Returns: Number of proceeses that are in the middle of XTVFS API functions execution.
\*===========================================================================*/
void InOutFinish(void);

XTVFSSTATUS InitSync(int diskno);
/*!<
  \Description: Initialize the XHddLowDMA sync semaphor
  \Parameters:  
    \- diskno   : in: Disk number.
  \Returns: XTVFS_SUCCEED if ok.
\*===========================================================================*/

void INOUT_EnableDisableLongSemHoldReport(int isEnabled);
/*!<
  \Description: 	Enable or disable the error print related with holding a semaphore for a long period.
			Purpose is to allow disabling the print in cases like calling the "dir" function which is 
			expected to take long from within the mount process.
  \Parameters:  
    \- diskno   : in:isEnabled - 0 for disable and 1 for enable
  \*===========================================================================*/



#endif  /* H_IN_OUT */








