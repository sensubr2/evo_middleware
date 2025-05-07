/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           :  CableVision
*  Task/Module Name       :  PLAYER
*  File Name              :  player_ofsinterface.h
*  Author                 :  Pranay A
*  Originated             :  April 5 2013
*
*  Description            :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:    $$ Date:     $
*
******************************************************************************/

#ifndef PLAYER_OFSINTERFACE_H_
#define PLAYER_OFSINTERFACE_H_


#define HTTP_CONTENT_LENGTH_STRING_LEN         (20)
#define MAX_SERVER_LIST (10)
#define MIN(a,b) ((a) < (b))? (a) : (b)
#define HTTP_REQ_INVALID_OBJECT_TAG (0xFFFFFFFF)
#define PRINT_ON_CONDITION(X,Y) {if(X) {PLAYER_MSG (Y);}}
#define HTTP_TIMEOUT (5)/* secs*/

typedef  STATUS (*SETOFSPROPERTY)(OBJ_TAG object_tag);

typedef STATUS (*PLAYER_GENERIC_HANDLER)(void * generic_payload);

typedef struct __generic_pld_tag
{
    PLAYER_GENERIC_HANDLER player_event_handler;

}GENERIC_PAYLOAD;

typedef void (*player_callback)(void *payload,UBYTE payload_size);


typedef struct __player_callback_hndlr__
{
    ULONG           event;
    player_callback    Handler;

}PLAYER_CALLBACK_HANDLER;


typedef struct __pl_player_obj_header_acquired
{
   PLAYER_GENERIC_HANDLER player_event_handler;
   PL_OFS_OBJ_HEADER_ACQUIRED http_ofs_payload;
}PL_PLAYER_OBJ_HEADER_ACQUIRED;

typedef struct __pl_player_object_acquired
{
   PLAYER_GENERIC_HANDLER player_event_handler;
   PL_OFS_OBJECT_ACQUIRED http_ofs_payload;
}PL_PLAYER_OBJECT_ACQUIRED;

typedef struct __pl_player_object_not_acquired
{
   PLAYER_GENERIC_HANDLER player_event_handler;
   PL_OFS_OBJECT_NOT_ACQUIRED http_ofs_payload;
}PL_PLAYER_OBJECT_NOT_ACQUIRED;

void Ofs_Server_Selection_CB(ULONG event, void *payload, UBYTE payload_size);
STATUS VodCablePlayerSendHttpRequest(VOD_CABLE_PLAYER_SESSION *session,UBYTE *srm_url);




#endif
