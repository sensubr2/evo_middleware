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
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  nfp_keyboard
*  File Name           :  nfp_keyboard.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/



/*****************************************************************************
*
* Function Name :   KEYBOARD_Activate
* Description   :   callback registered in netfront engine
* Parameters    :
* Changes       :
* Returns       :   slim_bool
*                    slim_true : callback is not successful
*                    slim_false: callback is successful
*
*****************************************************************************/
slim_bool KEYBOARD_Activate(NF_ENGINE_DATA_TYPE_EPanel self, void* arg, NF_ENGINE_DATA_TYPE_EFepParam *in_param);

/*****************************************************************************
*
* Function Name :   KEYBOARD_Handler
* Description   :   call-back function to handle keyboard trigger event.
* Parameters    :
* Changes       :
* Returns       :   None
*
*****************************************************************************/
void KEYBOARD_Handler(void);


