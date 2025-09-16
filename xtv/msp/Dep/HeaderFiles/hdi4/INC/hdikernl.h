/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdikernl.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:40  $
*
******************************************************************************/

#ifndef _HDIKERNL_H
#define _HDIKERNL_H


/* processor support */

typedef enum trap_numbers
{
    SW_TRAP_0 = 0,
    SW_TRAP_1 = 1,
    SW_TRAP_2 = 2,
    SW_TRAP_3 = 3,
    SW_TRAP_4 = 4,
    SW_TRAP_5 = 5,
    SW_TRAP_6 = 6,
    SW_TRAP_7 = 7
} TRAP_NUMBERS;

extern HDI_STATUS HDISetSoftwareTrap (TRAP_NUMBERS number,
                                      void (*trap_routine) (void));
extern void HDIInitVectorTable (void);



#endif /* #ifndef _HDIKERNL_H */

