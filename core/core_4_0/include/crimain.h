/*****************************************************************************
 *  Copyright (c) 2001  : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : XTV
 *  Task/Module Name    :
 *  File Name           : crimain.h
 *  Author              : NDS
 *  Creation Date       :
 *
 *  Description         : Contains function handlers for CRID interface task
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.0  $$Author:   pramodm  $$Date:   Oct 25 2005 16:16:12  $
 *
 ******************************************************************************/

#ifndef CRI_MAIN_H
#define CRI_MAIN_H

STATUS CridActionAddCRID(void * payload);
STATUS CridActionDeleteCRID(void * payload);
STATUS CridActionReleaseHndl(void * payload);
STATUS CridActionMatchedID(void * payload);
STATUS CridActionSearchInit(void * payload);
STATUS CridActionStorePushCRID(void * payload);
STATUS CridActionPostMatches(void * payload);
STATUS CridActionReleaseEvnt(void * payload);
STATUS CridActionDeleteEvnt(void * payload);
STATUS CridActionAddCRIDToList(void *payload);
STATUS CridActionDeleteCRIDFromList(void *payload);
STATUS CridActionNextEvent(void *payload);

#endif /* CRI_MAIN_H */
