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
*  File Name              :  player_serverselection.h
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

#ifndef PLAYER_SERVERSELECTION_H
#define PLAYER_SERVERSELECTION_H

#define MAX_NUM_OF_SERVERS               (5)



typedef struct Player_server_info_t
{
    char    ip[IPV4_ADDRESS_STRING_LENGTH];
    USHORT  port;
    USHORT  load;
    ULONG   server_capacity;
} PLAYER_SERVER_INFO;

typedef struct Player_server_ip_t
{
    char    ip[IPV4_ADDRESS_STRING_LENGTH];
    USHORT  port;
} PLAYER_SERVER_IP;

typedef struct Player_server_info_list_t_
{
    ULONG               no_of_server;
    PLAYER_SERVER_INFO  server_info_l[MAX_NUM_OF_SERVERS];
} PLAYER_SERVER_INFOLIST;

STATUS ExtractVODServerIP(MEMORY_OBJECT *mem_block, ULONG service_grp_id,PLAYER_SERVER_IP* server_list);
STATUS GetIpAddrofServer(PLAYER_SERVER_INFOLIST* server_info_list,PLAYER_SERVER_IP *serv_info);

#endif
