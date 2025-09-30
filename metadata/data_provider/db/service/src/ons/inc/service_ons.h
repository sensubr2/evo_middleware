/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************/

/*! \file ons_db.h
 *  \brief
 *  Interface to deal with Other Network Service Service cache maintanence
 *  and persistent storage
 *
 *  \author
 *  \see
 */


#ifndef __SERVICE_ONS_H__
#define __SERVICE_ONS_H__

SYSTEM_STATUS DBS_ONS_ProcessNewTsFound(void *payload, bool *notify);
SYSTEM_STATUS DBS_ONS_ProcessNewTsFoundEx(void *payload, bool *notify);
SYSTEM_STATUS DBS_ONS_ProcessNewChannelFound( void *payload,
                                                DBS_PL_APP_NEW_CHANNEL_FOUND *app_new_channel_payload,
                                                                                            bool *notify);

#endif /* __SERVICE_ONS_H__*/


