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
*  File Name           :  ServerSocketListener.java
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
 * asynchronous Socket events relating to a {@link java.net.ServerSocket} object.
 */

public interface ServerSocketListener extends java.util.EventListener {

    /**
     * Register for a connection complete call back.
     */
	 final public static int  SSOCKET_CONNECTION_COMPLETED = 0x0001;

    /**
     * Register for a call back when an error occured on the connection.
     */
     final public static int  SSOCKET_SOCKET_ERROR = 0x0040;
	 
    /**
     * Indicates interest in receiving all the mentioned flags.
     */
     final public static int  SSOCKET_ALL = SSOCKET_CONNECTION_COMPLETED |
										SSOCKET_SOCKET_ERROR ;
	 

    /**
     * Invoked when the Asynchronous event of connection by a client  is signaled.
     *
     * @param   SocketId Socket ID of the client socket connected. Further read/writes on 
     *                the client should be done with this Id.
     *
     * @param   flags   A bit field that indicates the change of status that
     *                  occurred. The values supported will depend on the values
     *                  specified for the listenerFlags argument when constructing
     *                  the {@link java.net.ServerSocket} object. This may be one
     *                  of the following values:
     *                  {@link ServerSocketListener#SSOCKET_CONNECTION_COMPLETED},
     *                  {@link ServerSocketListener#SSOCKET_SOCKET_ERROR}
     * @param   errCode Indicates an error, if any, with a non zero value.
     *
     */

    public void ServerSocketCallback(Socket SocketId, int flags, int errCode);
}

