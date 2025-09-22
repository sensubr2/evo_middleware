/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the RASP Test application header for RASP driver testing.

 	Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: rasptest.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 2/08/05 11:21a $

\*****************************************************************************/
#ifndef _RASP_TEST_H_
#define _RASP_TEST_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS RaspTestInit(void);
/*!<
	\Description:
  		Initializing the Rasp Test Application.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS RaspTestStart(RASP_RECORD_OBJECT *pObject);
/*!<
  \Description:
 		Starts a Rasp Test for object.

  \Parameters:
      	pObject : sturct contains the requested all data for this test.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS RaspTestStop(XCONNECTION	xConnection);
/*!<
  \Description:
 		Stop a Rasp Test for xConnection.

  \Parameters:
      	pObject : xConnection to stop test on.

  \Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/



/* Utilily functions to monitor RASP HIGH Tast - Queue size */
void RaspHigh_QCounter_inc();			    /* Increase Q Counter */
void RaspHigh_QCounter_dec();				/* Decrease Q Counter */
int  RaspHigh_QCounter_get();				/* Get Q Counter */
void RaspHigh_QCounter_set(int counter);     /* Set Q Counter */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _RASP_DEF_H_ */
