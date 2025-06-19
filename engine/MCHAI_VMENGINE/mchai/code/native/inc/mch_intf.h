/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Mchai internal interfaces
*  Task/Module Name    :  Mchai
*  File Name           :  mch_intf.h
*  Author              :  Alan Mardell
*
*  Description         :  Interfaces implemented in Mchai
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   mardella  $$Date:   Mar 18 2005 15:51:12  $
*
******************************************************************************/

STATUS mchai_ixtv_handler(ULONG interface_identifier, void *params);

STATUS mchai_xtreamplay_handler(ULONG interface_identifier, void *params);

STATUS VideoFrameTickHandler(ULONG event, void *payload);

void com_nds_core_daVinci_XtreamPlay_shutdown(void);

STATUS mchai_reset_lowbattery_status(ULONG interface_identifier, void *params);

