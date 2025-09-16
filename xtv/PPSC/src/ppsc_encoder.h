/*****************************************************************************
*  Copyright (c) 2013  : CISCO Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_encoder.h
*  Author            : Dilip Kumar
*  Originated        : 13/09/2013
*
*  Description       : Prototypes of PPSC encoder interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _PPSC_ENCODER_H_
#define _PPSC_ENCODER_H_

PPSC_INT_STATUS PPSC_FrameHTTPRequestBody(PPSC_INT_REQUEST_PARAMETERS *p_params,
                                          uint8_t **pp_req_obj_str);

#endif /* _PPSC_ENCODER_H_ */

