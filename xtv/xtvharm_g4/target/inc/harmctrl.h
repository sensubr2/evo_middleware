/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This header file is the Harmonizer control file that contains 
	definitions of flags and methods that handle these flags.
	These flags are used to control some special messages that sent
	by the HOST, and should influance the TARGET. An example for 
	such a message is the STOP message for the File-System Automation.

 	Created by Yoram Sabban Jun 2006
  ===========================================================================
  VSS file:    $Workfile: harmctrl.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 6/08/05 1:29p $

\*****************************************************************************/
#ifndef _HARMCTRL_H_
#define _HARMCTRL_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Function prototype
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
XBOOL get_FS_Auto_STOP_flag(void); /* Returns the FS Auto flag status. */
/*!<
  \Description: Return XTRUE, if the FS Auto STOP flag is set , 
				otherwise it returns XFALSE.
  \Parameters: None
  \Returns: 
    - XBOOL : XTRUE if the FS Auto flag is set, XFALSE otherwise.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
void clear_FS_Auto_STOP_flag(void); /* Clear the FS Auto flag. */
/*!<
  \Description: Clear the FS Auto STOP flag.
  \Parameters: None
  \Returns: None
\*---------------------------------------------------------------------------*/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
