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
*  Task/Module Name    :  Remote Booking Module					              *
*  File Name           :  remotebook.h		                                  *
*  Author              :  Aditya Agarwal                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Remote Booking module        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.00.0.0  $$Author:adityaa  $$Date:   Apr 28 2008 16:34:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _REMOTEBOOK_H
#define _REMOTEBOOK_H

#include "apicaprv.h"

#include "service_common.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"

#include "lpsapi_remotebook.h"

#define _in_
#define _out_
#define _in_out_

/*********************External Functions exposed*****************************/

/*************************************************************************/
/* Function:     ENGAPIXtvEimProcessRemoteBooking                   	 */
/*                                                                       */
/*                                                                       */
/* Parameters:   _in_    seconds                                         */
/*               _out_   ansi_time                                       */
/*************************************************************************/
STATUS
    REMOTEBOOK_ProcessRemoteBooking(UBYTE *payload);

#endif  /* _REMOTEBOOK_H */

