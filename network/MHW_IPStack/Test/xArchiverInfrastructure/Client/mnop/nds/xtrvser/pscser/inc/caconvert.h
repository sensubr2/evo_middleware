/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: CAConvert.h $    $Revision: 3 $
  VSS last change:    $Author: Isloutsk $    $Date: 6/01/04 2:37p $    $Modtime: 5/23/04 6:24p $
  
\*****************************************************************************/

#ifndef _CA_CONVERT_H_
#define _CA_CONVERT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Init(void);
/*!<
  \Description: Initializes CACONVERT module
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Run(void);
/*!<
  \Description: Runs conversions if required
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Term(void);
/*!<
  \Description: Terminates conversions
				NOTE: this function HAVE TO BE called from NOT PSC thread ONLY!!!
				In another case this will cause to deadlock.
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Notify(_in_ E_PSC_EVENT event, 
								 _in_ PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Motifies CACONVERT module 
  \Parameters: 
      \- event :		event type
      \- pEventData :	data about event
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_ReceiveMessage(_in_ XMSG *msg);
/*!<
  \Description:	Message handler 
  \Parameters:	
      \- msg :	message
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_SetConversionRequired(XPROGRAM_ID prog_id,
												XBOOL conversion_required);
/*!<
  \Description: Sets flag to a program that it requires conversion or not
  \Parameters: 
      \- prog_id : program id
      \- conversion_required :	XTRUE - conversion is required
								XFALSE - conversion is not required
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_ProgramIsConverting(XPROGRAM_ID prog_id,
											  XBOOL* pIsConverting);
/*!<
  \Description: checks whether a program is converting or not
  \Parameters: 
      \- prog_id : program id
      \- isConverting : is converting or no
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_StopConversion(XPROGRAM_ID prog_id);
/*!<
  \Description: Stops conversion of a program. 
				Sets flag that conversion is not required in the future.
  \Parameters: 
      \- prog_id : program id
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_IsScheduled(XPROGRAM_ID prog_id, XBOOL* pIsScheduled);
/*!<
  \Description:		Checks whether that program scheduled to conversion or not
  \Parameters: 
      \- prog_id :		prog_id of the program
      \- pIsScheduled : XTRUE if it was scheduled
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CACONVERT_ConversionIsActive(void);
/*!<
  \Description: Returns XTRUE if at least one conversion is processed
  \Parameters: 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CACONVERT_Refresh(void);
/*!<
  \Description: Reschedules events nearest to PED to conversion
  \Parameters: 
  \Returns: 
\*===========================================================================*/

#endif

