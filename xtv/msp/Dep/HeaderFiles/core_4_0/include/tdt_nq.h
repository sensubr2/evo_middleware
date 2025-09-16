/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  DVBSI
*  File Name           :  tdt_nq.h
*  Author              :  Chris Power
*  Originated          :  
*
*  Description         :  TDT table enquiry functions.
*
******************************************************************************/

#ifndef __TDT_NQ_H__
#define __TDT_NQ_H__

STATUS GetTimeOffset(COUNTRY_CODE temp_country,
                     UBYTE temp_region,
                     TIME_OFFSET *seconds_offset);

#endif /* __TDT_NQ_H__ */
