/************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmccaps.h
*  Author              :  Galen Joseph
*  Originated          :  17/04/2005
*
*  Description         : Declare Closed Caption event handler functions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   powerd  $$Date:   Sep 19 2006 17:34:02  $
*
******************************************************************************/

#ifndef _SVMCCAPS_HEADER
#define _SVMCCAPS_HEADER

STATUS ActionSMCCSetService(void *p_payload);
STATUS ActionSMCCPresent(void *payload);
STATUS ActionSMCCNotPresent(void *payload);
STATUS ActionSMCCError(void *payload);
STATUS ActionSMCCServicesFound(void *p_payload);

#ifdef HDTV
STATUS smccSetAspectRatio(ASPECT_RATIOS tAspectRatio, DISPLAY_MODE tDisplayFormat);
#endif

#endif


