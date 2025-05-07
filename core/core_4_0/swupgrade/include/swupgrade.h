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
*  Project Name        :  CORE
*  Task/Module Name    :  SWUPGRADE
*  File Name           :  swuprade.h
*  Author              :  Vasundhara Kamat
*  Originated          :  apr 24, 2018
*
*  Description         :  Header file for all SW upgrade internal interfaces
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   apr 24 2018 11:41:34  $
*
******************************************************************************/

#ifndef SWUPGRADE_HEADER
#define SWUPGRADE_HEADER

SW_UPGRADE_API_STATUS HandleSwupgradeEvents(ULONG event, void *payload);

#endif /* SWUPGRADE_HEADER */

