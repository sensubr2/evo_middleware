/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  
*  Task/Module Name    :  
*  File Name           :  NBSocketListener.java
*  Author              :  
*  Originated          :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   gibsonw  $$Date:   Oct 16 2003 15:27:24  $
*
******************************************************************************/

package java.net;


/**
 * An object that implements this interface is used by an application to receive
 * asynchronous Socket events relating to a {@link java.net.NBSocket} object.
 */

public interface NBSocketListener extends java.util.EventListener {

    /**
     * Register for a connection complete call back (TCP socket only).
     */
	 final public static int  NBSOCKET_CONNECTION_COMPLETED = 0x0001;


    /**
     * Register for a call back when incoming data has arrived from peer.
     */
	 final public static int  NBSOCKET_RECV = 0x0004;

    /* Commented to be in sync with MHDK, HDI & CDI */

	 /*final public static int  NBSOCKET_RECV_OOB = 0x0008;*/ 

     /* final public static int  NBSOCKET_SEND_COMPLETED = 0x0010;*/

     /*final public static int  NBSOCKET_REMOTE_CLOSE = 0x0020;*/
	 
     /*final public static int  NBSOCKET_RESET = 0x0080;*/

    /**
     * Register for a call back when an error occured on the connection.
     */
     final public static int  NBSOCKET_SOCKET_ERROR = 0x0040;
	 
    /**
     * Register for a call back when the user issued close has completed 
     * (TCP socket only).
     */
     final public static int  NBSOCKET_CLOSE_COMPLT = 0x0100;
	 
    /**
     * Indicates that there is more room on the send queue. The user can now
	 * send more data on the connection given by the socketDescriptor
     */
     final public static int  NBSOCKET_WRITE_READY = 0x0200;
	 
    /**
     * Indicates interest in receiving all the above mentioned flags.
     */
     final public static int  NBSOCKET_ALL = NBSOCKET_CONNECTION_COMPLETED |
										NBSOCKET_RECV|
										NBSOCKET_SOCKET_ERROR|
										NBSOCKET_CLOSE_COMPLT|
										NBSOCKET_WRITE_READY ;
	 

    /**
     * Invoked when the Asynchronous event is signaled for a {@link java.net.NBSocket} object.
     *
     * @param   nbSocketId Socket ID.
     * @param   flags   A bit field that indicates the change of status that
     *                  occurred. The values supported will depend on the values
     *                  specified for the listenerFlags argument when constructing
     *                  the {@link java.net.NBSocket} object. This may be one
     *                  of the following values:
     *                  {@link NBSocketListener#NBSOCKET_CONNECTION_COMPLETED},
     *                  {@link NBSocketListener#NBSOCKET_RECV}
     *                  {@link NBSocketListener#NBSOCKET_SOCKET_ERROR},
     *                  {@link NBSocketListener#NBSOCKET_CLOSE_COMPLT}
     *                  {@link NBSocketListener#NBSOCKET_WRITE_READY}     
     * @param   errCode Indicates the Error code
     */
    public void NBSocketCallback(NBSocket nbSocketId, int flags, int errCode);
}