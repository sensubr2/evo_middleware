/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  CDS Remote action Handling                          *
*  File Name           :  remotecdsaction.h                                   *
*  Author              :  Franklin Jesudhas                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Handles remote CDS commands from companion device   *
*  Refer doc. NDS_MW_CORE_PVR_PLUGIN_API_Reference_Manual                     *
*******************************************************************************/

#ifndef _REMOTECDSACTION_H
#define _REMOTECDSACTION_H

/***************Macro Defines**************************************************/
/**
* In brief- TRANSFROM ACTION REQUEST IN PROGRESS,NOT YET COMPLETED.
*
* It occurs when the transform action requestes are processed asynchronously.
* [ex:Queue managment transform actions].   If this status is returned while
* processing the TFM action requests , the action reply will not be notified
* to UMS-DM plugin,  the action status will be notified  asynchronously,once
* the TFM request is processed completely.
**/
#define REQUEST_IN_PROGRESS         (0xFF)

/***************Structures*****************************************************/
typedef struct _CDS_ACTION_DESCRIPTOR_DATA
{
    ULONG program_id;
    ULONG private_data;
    ULONG queue_position;
    ULONG queue_size;
    USHORT action_id;
    UBYTE action_status;
}CDS_ACTION_DESCRIPTOR_DATA;

/***************External API declarations**************************************/

/******************************************************************************/
/* Function   : REMOTECDSACTION_Handler                                       */
/*                                                                            */
/* Description: Handler for the remote cds actions.                           */
/*                                                                            */
/* Parameters : _in_ ULONG event                                              */
/*              _in_ void *payload                                            */
/* Returns  : STATUS                                                          */
/*                                                                            */
/******************************************************************************/
STATUS REMOTECDSACTION_Handler (_in_ ULONG event, _in_ void *payload);

/******************************************************************************/
/* Function   : REMOTECDSACTION_ConstructAndNotifyActionReply                 */
/*                                                                            */
/* Description: Construct and notify actions response                         */
/*                                                                            */
/* Parameters : _in_ CDS_ACTION_DESCRIPTOR_DATA *reply_desc_data              */
/*                                                                            */
/* Returns  : STATUS                                                          */
/*                                                                            */
/******************************************************************************/
STATUS REMOTECDSACTION_ConstructAndNotifyActionReply(_in_ CDS_ACTION_DESCRIPTOR_DATA *reply_desc_data);
#endif /* _REMOTECDSACTION_H */

