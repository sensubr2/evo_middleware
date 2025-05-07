/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    Treck IP Stack
*  File Name           :    extsock.h
*  Author              :    Neil H. Thomas
*  Creation Date       :    12 November 2002
*
*  Description         :    This contains declarations for functionality added
*                      :    to the Treck stack
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   THOMASN  $$Date:   Dec 02 2002 10:45:34  $
*
******************************************************************************/

#ifndef EXTSOCK_H_INCLUDED
#define EXTSOCK_H_INCLUDED

/*! \file extsock.h
 *  
 * \brief API for Treck IP Stack Module.
 *  This contains declarations for functionality added to the Treck stack
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup extsock_defines 
 * @{
 */

/*! \brief  Asynchronous socket callback flags */
#define API_CB_CONNECT_COMPLT   TM_CB_CONNECT_COMPLT 
                    /*!< Callback connect from application completed */
#define API_CB_ACCEPT           TM_CB_ACCEPT 
                            /*!< Calback fromapplication accepted */
#define API_CB_RECV             TM_CB_RECV   
                            /*!< callback from application received */
#define API_CB_SEND_COMPLT      TM_CB_SEND_COMPLT
                      /*!< Callback sent from application completed */
#define API_CB_REMOTE_CLOSE     TM_CB_REMOTE_CLOSE
                      /*!< Remote callback from applicatinon closed */
#define API_CB_SOCKET_ERROR     TM_CB_SOCKET_ERROR
                       /*!< Socket error in callback from application */
#define API_CB_RESET            TM_CB_RESET       
                              /*!< Resetting of application callback */
#define API_CB_WRITE_READY      TM_CB_WRITE_READY 
                        /*!< Application callback is ready for writing */
/*! @} */

/*! \brief  Function used to register for notification of socket events */
extern int SocketRegisterEvent(const int s,
                               const int event_flags,
                               const OS_EVENT *queue);
/**************
 *  typedefs  *
 **************/

/*! \ingroup extsock_typedefs  
 * @{
 */
/*! \brief  asynchronous sockets notification event */
typedef struct
{
	int	s;
	int	event_flags;
	int     errcode;
} PL_SOCKET_NOTIFY;
/*! @} */

#endif
