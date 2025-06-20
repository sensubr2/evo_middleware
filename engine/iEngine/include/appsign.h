/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API Phase 2.5
*  Task/Module Name    :    API
*  File Name           :    apitype.h
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.11  $$Author:   prakashk  $$Date:   Jan 25 2007 11:14:06  $
*
******************************************************************************/

#ifndef APPSIGN_H
#define APPSIGN_H

#ifdef FEATURE_APPLICATION_SIGNING
/* Stores all data associated with handling the iVG configuration object */
typedef struct
{
    MEMORY_TAG szUrlTag;                /* Memory tag for URL of hashfile */
    MEMORY_TAG dataTag;                 /* Memory tag for config object data */
	UBYTE	   flags;					/* Modification monitor */

}NDS_HASHFILE;

STATUS APPSIGN_ProcessHashfileAcquired(PL_OFS_OBJECT_ACQUIRED *pl);
STATUS APPSIGN_HashfileObjectUpdated(PL_OFS_MONITORED_OBJECT_UPDATED *pl);
STATUS APPSIGN_HashfileNotAccquired(PL_OFS_OBJECT_NOT_ACQUIRED *pl);

#endif /*FEATURE_APPLICATION_SIGNING*/

#endif

