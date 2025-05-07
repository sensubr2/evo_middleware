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
*  Project Name        : VOD over CABLE
*  Task/Module Name    : PLAYER
*  File Name           : v_cable.h
*  Author              : Felix J
*  Originated          : Aug 31, 2007
*
*  Description         : CABLE VOD Player data structures and prototypes
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef V_CABLE_H
#define V_CABLE_H
#include "apiofs.h"
#include "mem_obj.h"
#define MAX_VOD_CABLE_PLAYER_SESSIONS  (1)

#define VOD_SERVER_URL_LENGTH (254)

typedef struct cable_player_tag
{
    PLAYER_CLASS *player_object;
    PLAYER_SESSION_CLASS *session_object;
}CABLE_PLAYER_VCAL_TAG;

/* Session data structure */
typedef struct vod_cable_player_session
{
    PLAYER_SESSION_CLASS session_object;
    ULONG group_id;
    ULONG   flags;
    UBYTE   *fecm;
    UBYTE   *assetID;
    USHORT  fecm_len;
    USHORT  assetID_len;
    CABLE_PLAYER_VCAL_TAG vcal_tag;
    /* CQ899404 */
    ULONG   content_duration;
    /*CR ULive01504118*/
    OBJ_TAG object_tag;
    MEMORY_OBJECT mem_block;
}VOD_CABLE_PLAYER_SESSION;

typedef struct vod_cable_player_class
{
    /* Parent classes */
    PLAYER_CLASS player;
    VOD_CABLE_PLAYER_SESSION vod_cable_session[MAX_VOD_CABLE_PLAYER_SESSIONS];

    /* VOD-CABLE Player Specific stuff needs to go here */
}VOD_CABLE_PLAYER_CLASS;

extern VOD_CABLE_PLAYER_CLASS g_vod_cable_player;

/* For Dummy Check in*/

#endif /*!V_CABLE_H*/
