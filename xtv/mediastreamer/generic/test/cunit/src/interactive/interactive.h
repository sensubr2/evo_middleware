/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef INTERACTIVE_H_
#define INTERACTIVE_H_

/*****************************************************************************\
Include files
\*****************************************************************************/

/*****************************************************************************\
Definition
\*****************************************************************************/

/* max recordings done by interactive */
#define MAX_RECORDINGS 30 

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/**  @brief Initialize interactive interface.
*
*  @return 0 if completed successfully, other status value if an error occurred.
*/
int INTERACTIVE_Init(void);


/*===========================================================================*/
/**  @brief Terminates interactive interface.
*
*  @return 0 if completed successfully, other status value if an error occurred.
*/
int INTERACTIVE_Terminate(void);


#endif /* INTERACTIVE_H_ */

