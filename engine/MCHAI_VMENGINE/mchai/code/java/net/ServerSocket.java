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
*  Project Name        :  iTV Engine
*  Task/Module Name    :  java.net.ServerSocket
*  File Name           :  ServerSocket.java
*  Author              :  Briju Mohan
*  Originated          :  2rd Jul 2014
*  Description         :  This class provides the TCP Server Socket
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:     $$Author:     $$Date:   
*
******************************************************************************/

package java.net;

import java.io.InputStream;
import java.io.OutputStream;
import java.io.IOException;
import java.lang.IllegalArgumentException;
import com.nds.core.FeatureNotSupportedException;


/**
 * This class provides server socket functionality. The server socket waits for connection requests aynchronously.
 *
 * <p>
 * @see java.net.ServerSocketListener
 * </p>
 */

public class ServerSocket
{
	private int server_socket;
	private int port;
	private Socket client_socket;

	boolean closed = true;

	private PrivateServerSocketListener privateSockListener;
    private ServerSocketListener sslistener;
    private int interestedFlags;

	public static final boolean featureEnabled = true;

	
	private  class PrivateServerSocketListener
	{
		ServerSocket sockObj;

		public void SSocketCB(Socket SocketID, int flags, int Errcode)
		{
//[FEATURE_SERVERSOCKET_SUPPORT_START]// && //[FEATURE_IP_SUPPORT_START]//
			System.out.println("SocketID  "+SocketID);
			
			System.out.println("client_socket  "+client_socket);
			
			SocketID.setConnected();


			/* call the event listener with the key event object */
			sslistener.ServerSocketCallback(SocketID, flags, 1);
//[FEATURE_SERVERSOCKET_SUPPORT_END]// && //[FEATURE_IP_SUPPORT_END]//
		}

		PrivateServerSocketListener(ServerSocket sockObj, ServerSocketListener listener, int flags)
		{
//[FEATURE_SERVERSOCKET_SUPPORT_START]// && //[FEATURE_IP_SUPPORT_START]//
			{
				/* Make sure that the object doesnt get GCed unless intended */
				this.sockObj = sockObj;
				com.nds.lang.Persistent.setPersistent(this);

				natAddServerSocketListener(this);
			}
//[FEATURE_SERVERSOCKET_SUPPORT_END]// && //[FEATURE_IP_SUPPORT_END]//
		}
	}
	
	/**
	* Creates a server socket and, by default, the server socket listens on port 8000.
	*
	* @param listener	   The asynchronous server socket event listener
	*
	* @param listenerFlags A bit field of the status changes to listen for. The values are defined in
	*  ServerSocketListener and should be bit-wise OR'd together. This may be one of the following values:
       * {@link ServerSocketListener#SSOCKET_CONNECTION_COMPLETED},
       * {@link ServerSocketListener#SSOCKET_SOCKET_ERROR}
	*
	* @exception IOException
	*				 if an I/O error occurs when creating the socket.
	*/
	public ServerSocket(ServerSocketListener listener, int listenerFlags)  throws IOException
	{
		//[FEATURE_SERVERSOCKET_SUPPORT_START]// && //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
			this.sslistener        = listener;
			this.interestedFlags = listenerFlags;

			if ((listener != null))
			{
				privateSockListener = new PrivateServerSocketListener(this, listener, listenerFlags);
			}
			else
			{
				throw new NullPointerException();
			}

			this.server_socket = natServerSocketCreate(0);
			if(this.server_socket == 0)
			{
				throw new IOException("Server Socket creation failed");
			}
			else
			{
				this.closed = false;
			}

		}
        else
        //[FEATURE_SERVERSOCKET_SUPPORT_END]// && //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SERVERSOCKET_SUPPORT);
        }
	}

	/**
	* Creates a server socket bound to the specified port.
	*
	* @param port
	*			 Valid port number. Default port 8000 is assigned if 0

	* @param listener	   The asynchronous server socket event listener
	*
	* @param listenerFlags A bit field of the status changes to listen for. The values are defined in
	*  ServerSocketListener and should be bit-wise OR'd together. This may be one of the following values:
       * {@link ServerSocketListener#SSOCKET_CONNECTION_COMPLETED},
       * {@link ServerSocketListener#SSOCKET_SOCKET_ERROR}
       *
	*
	* @exception IOException
	*				 if an I/O error occurs when creating the socket.
	*
	*/
	public ServerSocket(int port, ServerSocketListener listener, int listenerFlags) throws IOException
	{
		//[FEATURE_SERVERSOCKET_SUPPORT_START]// && //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
			this.sslistener        = listener;
			this.interestedFlags = listenerFlags;

			if ((listener != null))
			{
			privateSockListener = new PrivateServerSocketListener(this, listener, listenerFlags);
			}
			else
			{
			throw new NullPointerException();
			}

			this.server_socket = natServerSocketCreate(port);
			if(this.server_socket == 0)
			{
			throw new IOException("Server Socket creation failed");
			}
			else
			{
				this.closed = false;
			}
		}
        else
        //[FEATURE_SERVERSOCKET_SUPPORT_END]// && //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SERVERSOCKET_SUPPORT);
        }
	}


	/**
	* A non-bloking call that listens for a connection to be made on this server socket by a client.
	* The method is non-blocking and connection status is notified by ServerSocketListener.
	*
	* @param none
	*
	* @exception IOException
	*				 if an I/O error.
	*
	*/
	public void accept() throws IOException
	{
//[FEATURE_SERVERSOCKET_SUPPORT_START]// && //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {	
			client_socket = new Socket();
			int ssAccept = natServerSocketAccept(this.server_socket, client_socket);
			if (ssAccept != 0)
			{
				throw new IOException("accept failed");
			}
		}
        else
//[FEATURE_SERVERSOCKET_SUPPORT_END]// && //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SERVERSOCKET_SUPPORT);
        }
	}

	/**
	* Closes the server socket
	*
	* @param none
	*
	* @exception IOException
	*				 if an I/O error occurs when closing the socket.
	*
	*/
	public void close() throws IOException
	{
//[FEATURE_SERVERSOCKET_SUPPORT_START]// && //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {	
			int ssClose;
			
			if (isClosed())
			{
				return;
			}
			
			com.nds.lang.Persistent.clearPersistent(privateSockListener);
			natRemoveServerSocketListener(privateSockListener);
			privateSockListener = null;
			
			ssClose = natServerSocketClose(server_socket);
			if (ssClose != 0)
			{
				throw new IOException("close failed");
			}
			else
			{
				this.closed = true;
			}
		}
        else
//[FEATURE_SERVERSOCKET_SUPPORT_END]// && //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SERVERSOCKET_SUPPORT);
        }
	}


   /**
     * Returns the closed state of the  server socket.
     *
     * @param none
     *
     * @return true if the socket has been closed
     *
     */
   	public boolean isClosed() {

        return closed;
    }

//[FEATURE_SERVERSOCKET_SUPPORT_START]//
	private native void natAddServerSocketListener(PrivateServerSocketListener listener);
	private native void natRemoveServerSocketListener(PrivateServerSocketListener listener);

	private native int natServerSocketCreate(int port);
	private native int natServerSocketAccept(int sock, Socket client_sock );
	private native int natServerSocketClose(int sock);
//[FEATURE_SERVERSOCKET_SUPPORT_END]//
	
}


