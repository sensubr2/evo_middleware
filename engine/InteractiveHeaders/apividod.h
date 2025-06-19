/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core   
*  Task/Module Name    : API 
*  File Name           : api_vod.h  
*  Author              : Neil H. Thomas   
*  Creation Date       : July 14 2003
*
*  Description         : Contains VOD related function prototypes 
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   THOMASN  $$Date:   Jul 15 2003 16:37:22  $
*
******************************************************************************/

#ifndef APIVIDOD_H
#define APIVIDOD_H

/* Used to request the node group id configured via localisation */
extern STATUS APIGetVodNodeGroupId(UBYTE *p_node_group_id, UBYTE node_group_id_length);

#endif
