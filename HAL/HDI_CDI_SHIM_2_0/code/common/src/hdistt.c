/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Fusion 1 (F1)
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdistt.c
*  Author              :  Jeremy Samways
*  Originated          :  16/02/05
*
*  Description         :  Source file for the self test task, normally this is
*                         provided within the driver library.
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:58  $
*
******************************************************************************/
#include "type.h"
#include "ucos.h"

OS_EVENT *STT_EV_QUEUE = NULL;
