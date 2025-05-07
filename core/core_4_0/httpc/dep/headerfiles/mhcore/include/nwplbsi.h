/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  DBMAN
*  File Name           :  nwplbsi.h
*  Author              :  Srinivasar / Rohit / Srikantaa
*  Originated          :  20-April-2011
*
*  Description         :  Contains the SI related function implementation for
*                      :  Network playback, mainly ABR, HTTP TS Playback and
*                         HTTP Non TS Playback.
******************************************************************************/

#ifndef __NW_PLB_SI_H__

#ifdef _DEBUG
#define DO_NULL_SANITY(A) (NULL != A)
#else
#define DO_NULL_SANITY(A) (1==1)
#endif /*_DEBUG*/

/*Other functions related to Service list etc will go in this latter*/
STATUS GetNwfDeliveryParams(const SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *delivery_params);
void IPServicesInit(void);
STATUS SetNwfDeliveryParams(SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *delivery_params);

STATUS ClearNwfDeliveryParams(const SERVICE_REF *service_ref);




#endif /*__NW_PLB_SI_H__*/
