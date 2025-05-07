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
*  File Name              :  player_selectVODservers.h
*  Author                 :  Sankar P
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

#ifndef PLAYER_SELECTVODSERVERS_H
#define PLAYER_SELECTVODSERVERS_H




#define MAX_SERVER_LOAD      (100)









enum {SERVER,NODEGROUP,IP_ADDR, PORT, LOAD, XML_TAG_END};



void InitPlayerXML(void);
STATUS PLAYER_XML_CreateContext(void);

#endif

