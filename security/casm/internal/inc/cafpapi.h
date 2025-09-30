/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  FPRNT
*  File Name           :  CAFPAPI.H
*  Author              :  Daniel Celano
*  Originated          :  25  / 10 / 2004
*
*  Description         :  Header file to be used for CA OSD functions.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   celanod  $$Date:   Oct 25 2004 15:47:08  $
*
******************************************************************************/

#ifndef _CAFPAPI_H_
#define _CAFPAPI_H_

/* Enum for CA OSD buffers */
typedef enum {
   CA_MSG_CA_OSD = 0,
   CA_MSG_CARD
} CA_MSG_BUFFER_TYPE;

#define CAOSD_TYPES 2

SHORT CA_MSG_Present(CA_MSG_BUFFER_TYPE buffer);
void CA_MSG_Null(CA_MSG_BUFFER_TYPE buffer);
void CA_MSG_Send(CA_MSG_BUFFER_TYPE buffer);
void CA_MSG_Store(CA_MSG_BUFFER_TYPE buffer, ULONG event, void * msgptr, ULONG msgsize);
void ActionCasm_ChangeInteractiveState(BOOLEAN * state);
void ActionCasm_ChangeInFullScreenState(BOOLEAN * state); /* CQ 795489 */
GCA_STATUS CaRegisterCLUT(const OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth);


#endif /* _CAFPAPI_H_ */
