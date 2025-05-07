/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : dal_init.h
*  Description     : prototypes for dal_animagik functions
*  Author          : uvaraja pandian
*  Module/Component: Graphics
*  Date            : 03-04-2012
********************************************************************************************** */
#ifndef DAL_ANIMAGIK_H_INCLUDED
#define DAL_ANIMAGIK_H_INCLUDED

extern int32_t DAL_createDefaultAnimDst( void );

extern int32_t DAL_destroyDefaultAnimDst(void);

extern AX_IMAGE_STRUCT DAL_getDefaultAnimDst(void);

extern BOOLEAN DAL_IsClearAnimBufferReqd(void);
#ifdef FEATURE_ANIMAGIK_V3
extern int32_t DAL_GetAnimDestinationPlaneProp(AX_IMAGE_HANDLE destPlaneObj, AX_RECT *outParams);
#endif /*FEATURE_ANIMAGIK_V3*/

#endif /*DAL_ANIMAGIK_H_INCLUDED*/

