/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Packaged Application   							  *
*  File Name           :  AppInit.c		                                      *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application startup.		  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   dipankard  $$Date:   Jun 21 2006 15:53:12  $ *
*                                                                             *
******************************************************************************/

#ifndef _PACKAGED_APP_H_
#define _PACKAGED_APP_H_

#define PACKAGED_APP_LOCATION           "/NDS/Apps"
#define PACKAGED_APP_LOCATION_ALIAS     "/EPG"
#define PACKAGED_APP_NAME               "EPG.crx"

/******************************************************************************
Function    : PACKAGEDAPP_Install

Description : To Install default EPG using App Store Module

Parameters  : void
Returns     : STATUS
*****************************************************************************/
STATUS PACKAGEDAPP_Install(void);

#endif /* _PACKAGED_APP_H_ */

