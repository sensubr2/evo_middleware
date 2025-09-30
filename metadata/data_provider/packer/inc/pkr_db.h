/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : D Packer
*  File Name           : pkr_db.c
*  Author              : Mazahir Andaleeb
*  Originated          : 04-August-2015
*
*  Description         : This module will be responsible for registering with EMD
*                        exposing db handles to be used by other urility modules
*                        (service / event etc).
*
******************************************************************************/
#ifndef __INC_PACKER_DB__
#define __INC_PACKER_DB__

/*****************************************************************************
* Function Name : PKR_DB_Init
* Description   : Registers as a DB Client
* Parameters    : void
* Changes       :
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS PKR_DB_Init(void);

/*****************************************************************************
* Function Name : PKR_DB_Term
* Description   : De Registers the DB Client
* Parameters    : void
* Changes       :
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS PKR_DB_Term( void );

/*****************************************************************************
* Function Name : PKR_DB_GetDBHandle
* Description   : Gets the DB client handle
* Parameters    : void
* Changes       :
* Returns       : DBC_CLIENT_HANDLE
*****************************************************************************/
DBC_CLIENT_HANDLE PKR_DB_GetDBHandle( void );


#endif /* _INC_PACKER_DB_ */



