/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    :
*  File Name           : ppm_timer.h
*  Author              : Shrinivas Kamath M
*  Originated          :
*
*  Description         : System timer / alarm interfaces for PPM
*
******************************************************************************/
#ifndef _PPM_TIMER_H_
#define _PPM_TIMER_H_

/* @brief : Create 1 sec timer with system util alarm */
PPM_INT_STATUS PPM_SecTimer_Create(void);

/* @brief : Timer expiry handler. */
void PPM_SecTimer_ExpiryHandler(void);

/* @brief : Timer lock for expiry handler. */
void PPM_SecTimer_CreateSemaphore(void);

#endif
