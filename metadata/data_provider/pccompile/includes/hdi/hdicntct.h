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
*  File Name           : hdicntct.h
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
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:38  $
*
******************************************************************************/

#ifndef _HDICNTCT_H
#define _HDICNTCT_H

#ifndef DEVICE_H       
#include "device.h"
#endif

extern HDI_STATUS HDISetContact (CONTACTS contact_id,
                                 BOOLEAN  closed);


#endif /* #ifndef _HDICNTCT_H */

