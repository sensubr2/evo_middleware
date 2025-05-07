/******************************************************************************
*  Copyright (c) 1996  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*  Project Name        : XTV
*  Task/Module Name    : CRID Resolver
*  File Name           : crtimes.c
*  Author              : Marjorie Jones
*  Originated          : 26/04/04
*
*  Description         : header file for time conversion routine prototypes
*                        needed by the CRID resolver
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   pramodm  $$Date:   Nov 10 2005 17:45:40  $
*
******************************************************************************/

#ifndef CR_TIMES_HEADER
#define CR_TIMES_HEADER

extern TIME_STAMP GetTimeStampNow(void);
ULONG ConvertExpiryDateToXTime(USHORT exp_date);
#endif     


