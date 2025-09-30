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
*  Task/Module Name    :  Netfront Opacity
*  File Name           :  nfopacity.h
*  Author              :  DeepjyotiS
*
*  Description         :
*
******************************************************************************/

#ifndef _NETFRONT_OPACITY_H_
#define _NETFRONT_OPACITY_H_

/* This complete file is under feature diversity */

#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY 
                                             
/*******************************************************************************
* Function Name :   NetFrontOpacity_Initialize
* Description   :   
*
* Parameters    :   IN: appEzFront - 
*
* Returns       :   void
*******************************************************************************/
void NetFrontOpacity_Initialize(NF_ENGINE_DATA_TYPE_EFront appEzFront);

/*******************************************************************************
* Function Name :   NetFrontOpacity_Finalize
* Description   :   
*
* Parameters    :   void
*
* Returns       :   void
*******************************************************************************/
void NetFrontOpacity_Finalize(void);

#endif  /* SLIM_CONFIG_CSS_LEVEL_3_OPACITY */

#endif /* END OF _NETFRONT_OPACITY_H_ */
