/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : XPUSH for Sky
*  Task/Module Name    : 
*  File Name           : bgt_ref.h
*  Author              : Nitzachon Azani
*  Originated          : 9/21/2005
*  
*  Description         : combine all the decleration relate to the modules that is handled by bgtask
*                      : 
*                      : 
*  
******************************************************************************
*  
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Revision: 1.0 $$Author: nazani $$Date: 9/21/2005 4:00:59 PM $
*  
******************************************************************************/

/*****************************************************************************
*                                     VSS                                    *
******************************************************************************
*$Archive: C:\Program Files\Microsoft Visual Studio\Common\MSDev98\Macros $ $Author: nazani $
*$Date: 9/21/2005 4:00:59 PM $ $Modtime: $
*$Revision: 1.0 $ $Workfile: $
*$History:  $ 	File history, VSS format
*/

#ifndef BGT_REF_H
#define BGT_REF_H
/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/
/*Add here the module specific function declarations*/
/*Series*/
/*===========================================================================*/
PUBFUNC XSTATUS SEQ_Start (void);
/*!<
  \Description: Starts the Series module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
XSTATUS SEQ_receiveMsg ( _in_ XMSG *msg);
/*!<
  \Description: Processes the recieved message
  \Parameters:
      \- p_msg : a pointer to the recieved message
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/




/*Rembook*/
/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_Start(void);
/*!<
  \Description: Starts the REMBOOK module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_ProcessMsg( _in_ XMSG* p_msg);
/*!<
  \Description: Processes the recieved message
  \Parameters:
      \- p_msg : a pointer to the recieved message
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/



/*XPUSH*/
/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_Start(void);
/*!<
  \Description: Starts the XPUSH module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPUSHSEQ_receiveMsg ( _in_ XMSG *msg);
/*!<
  \Description: Processes the recieved message
  \Parameters:
      \- p_msg : a pointer to the recieved message
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/


/*Crid Resolver*/
/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Init(void);
/*!<
  \Description: Starts the Crid Resolver module
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_HandleMsg ( _in_ XMSG *msg);
/*!<
  \Description: Processes the recieved message
  \Parameters: 
      \- msg : a pointer to the recieved message
  \Returns:  XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/


/* For Graceful Shutdown */
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_ReceiveMessage (XMSG *pMsg,XBOOL *pB_used);
/*!<
  \Description: Receive Messages for XUTILS modules
  \Parameters:
		pMsg - The message to pass to XTV Services
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/* Archive Manager */
/*===========================================================================*/
/** @brief Run the Archive Manager module (call from the bgtask).
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_Start(void);
/*===========================================================================*/

PUBFUNC XSTATUS MSPP_ReceiveMessage(_in_ XMSG *pMsg);
/*===========================================================================*/
/** @brief Receive Messages for the archive manager module
    @param[in] pMsg - A pointer to the message 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_ReceiveMessage(_in_ XMSG *pMsg);
/*===========================================================================*/


#endif/*BGT_REF_H*/
