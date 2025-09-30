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
*  Task/Module Name    :  Browser Menu
*  File Name           :  nfunittest.h
*  Author              :  Kannan Muthu
*
*  Description         :  API prototype for unit test
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NFUNITTEST_H_
#define _NFUNITTEST_H_

/*****************************************************************************
* Function Name :   cunit_MediaPlayer
* Description   :   API to start CUNIT test cases
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void cunit_MediaPlayer(void);

/*****************************************************************************
* Function Name :   cunit_Animagik
* Description   :   API to start Animagik unit test cases
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void cunit_Animagik(void);

/*****************************************************************************
* Function Name :   cunit_Canvas
* Description   :   API to start Canvas unit test cases
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void cunit_Canvas(void);
/*****************************************************************************
* Function Name :   cunit_Ime
* Description   :   API to start IME unit test cases
*
* Parameters    :   None
*
* Returns       :   void
*****************************************************************************/
void cunit_Ime(void);

#endif /* _NFUNITTEST_H_ */

