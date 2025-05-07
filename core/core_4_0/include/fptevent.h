/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  CA Interface: Finger print Task
*  File Name           :  fptevent.h
*  Author              :  
*  Originated          :  
*
*  Description         :  event definitions for fingerprinting
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   woznyb  $$Date:   12 Nov 1998 10:26:24  $
*
******************************************************************************/ 
                        
/* fingerprint events required by CA & screen manager */

#define FPT_OFFSET							0x64000000                                                     
#define FPT_EV_FINGERPRINT_REQUIRED         FPT_OFFSET + 1
#define FPT_EV_FINGERPRINT_CANCEL           FPT_OFFSET + 2
#define FPT_EV_CANCEL_FP_RETURN 			FPT_OFFSET + 4
#define FPT_EV_RETRY_BOOKING_TIMER          FPT_OFFSET + 5
#define FPT_EV_DISPLAY_TIMER_EXPIRED        FPT_OFFSET + 6
#define FPT_EV_AREA_PRE_EMPTED              FPT_OFFSET + 7
#define FPT_EV_AREA_ACK						FPT_OFFSET + 8
#define FPT_EV_DELAY_TIMER_EXPIRED          FPT_OFFSET + 9

