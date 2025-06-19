/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Cisco.                          *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for system context util Module     *
*  File Name           :  appe_sysutil.h                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with MGW server discovery         *
*                         and getting the services of it.                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

/*******************************************************************************
 *  Function Name : CreateSysUtilContext
 *  Description   : Creates the SystemUtil Context for NAVCLIENT
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
SYSTEM_STATUS APPENGINE_CreateSysUtilContext(void);

/*******************************************************************************
 *  Function Name : DestroySysUtilContext
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void APPENGINE_DestroySysUtilContext(void);

/*******************************************************************************
 *  Function Name : APPENGINE_GetSysUtilContext
 *  Description   :
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : SYSTEMUTIL_CTX_Context
 ******************************************************************************/
SYSTEMUTIL_CTX_Context APPENGINE_GetSysUtilContext(void);

