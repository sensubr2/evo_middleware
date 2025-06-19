/*****************************************************************************
*  Copyright (c) 2004 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : iEngine
*  Task/Module Name : private events for iEngine
*  File Name        : iengevnt.h
*  Author           : Chris Hall
*  Creation Date    : 23/03/2004
*
*  Description      : Declare private events that iEngine uses.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   kavithap  $$Date:   Dec 26 2005 14:37:58  $
*
******************************************************************************/
#ifndef IENGEVNT_H

#define IENGEVNT_H

#define EV_IENG           0x000C0000UL
#define EV_IENG_MASK      0xFFFF0000UL

#define EV_IENG_TIMER     (EV_IENG + 1)
#define EV_IENG_INIT_IVG  (EV_IENG + 2)
#define EV_IENG_CLOSE_IVG (EV_IENG + 3)
#define EV_IENG_INIT_APP_VERIFY (EV_IENG + 4)

typedef struct
{
    MEMORY_TAG startUrlTag;
} IENG_PL_INIT_IVG;

#endif
