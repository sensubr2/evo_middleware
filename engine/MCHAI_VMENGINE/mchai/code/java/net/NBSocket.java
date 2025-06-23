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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.CoreFile object implementation
*  File Name           :  CoreFile.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   waglet  $$Date:   Sep 15 2005 16:39:14  $
*
******************************************************************************/

package java.net;

import java.io.InputStream;
import java.io.OutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.FileNotFoundException;
import java.net.*;
import java.util.*;
import com.nds.core.FeatureNotSupportedException;
/**
 * This class provides client NonBlocking/Asynchronous socket functionality.
 *
 * <p>
 * @see java.net.InetSocketAddress
 * </p>
 */

public class NBSocket  extends Socket
{
    private PrivateNBSocketListener privateSockListener;
    private NBSocketListener listener;
    private int interestedFlags;

/*****************************************************************************************
*                DEBUG & TESTING
*****************************************************************************************/

    /*static Hashtable Error_hashtable = new Hashtable (  ) ;
    static Hashtable Flags_hashtable = new Hashtable (  ) ;*/

/*****************************************************************************************/
   private  class PrivateNBSocketListener {

         //[FEATURE_IP_SUPPORT_START]//
         NBSocket sockObj;
         //[FEATURE_IP_SUPPORT_END]//

         /* Called "magically" by native code. This method must be
         the first method defined in this class */
        public void NBSocketCB(NBSocket SocketID, int flags, int Errcode)
        {
            //[FEATURE_IP_SUPPORT_START]//
            {
                /*System.out.print("NBSOCK: this.closed -- " + SocketID.closed);*/


                /* If already closed, process only CLOSE_COMPLETE message */
                boolean bclose = ((flags & SocketID.listener.NBSOCKET_CLOSE_COMPLT) == SocketID.listener.NBSOCKET_CLOSE_COMPLT);
                if(bclose)
                {
                    /* convert to java errcodes & pass on to the application. */
                    int JErrcode = natConvertNBSocketErrorCode(Errcode);

                    /*System.out.print("NBSOCK: NBSOCKET_CLOSE_COMPLT "
                                + " Flag Rxed = "+flags+"("+NBSocket.Flags_hashtable.get(new Integer(flags))+")"
                                + " | Got errorcode = "+Errcode
                                + " --> " +NBSocket.Error_hashtable.get(new Integer(Errcode))
                                + " | Java Errocode = "+ Integer.toHexString(JErrcode)
                                + " | interestedFlags = "+ SocketID.interestedFlags );*/

                    SocketID.listener.NBSocketCallback(SocketID, flags, JErrcode);

                    try
                    {
                        SocketID.NBsocketRelease();
                        /* The Object is now safe to get GCed */
                        com.nds.lang.Persistent.clearPersistent(this);
                    }
                    catch(IOException s)
                    {
                        /*System.out.print("NBSOCK: IOException while NBsocketRelease() " + s);*/
                    }

                    return;
                }

                if (SocketID.isClosed())
                {

                    /* convert to java errcodes & pass on to the application. */
                    int JErrcode = natConvertNBSocketErrorCode(Errcode);
                    /*System.out.print("NBSOCK: ISCLOSED() "
                                + " Flag Rxed = "+flags+"("+NBSocket.Flags_hashtable.get(new Integer(flags))+")"
                                + " | Got errorcode = "+Errcode
                                + " --> " +NBSocket.Error_hashtable.get(new Integer(Errcode))
                                + " | Java Errocode = "+ Integer.toHexString(JErrcode)
                                + " | interestedFlags = "+ SocketID.interestedFlags );*/

                    /* Socket is already in the process of closing, so ignoring other messages. */
                    return;
                }

                /* If sock NOT closed, check for spurious RECV  */
                boolean bRecv = ((flags & SocketID.listener.NBSOCKET_RECV) == SocketID.listener.NBSOCKET_RECV);
                if(bRecv)
                {
                    int dataAvailable = 0;
                    try
                    {
                        dataAvailable = SocketID.getInputStream().available();
                        if(dataAvailable <= 0)
                        {

                            /*System.out.print("NBSOCK: flag before reset "+ Integer.toHexString(flags));*/

                            /*System.out.print("NBSOCK: Resetting NBSOCKET_RECV bit ");*/
                            flags &= ~(SocketID.listener.NBSOCKET_RECV );

                            /*System.out.print("NBSOCK: flag after "+ Integer.toHexString(flags));*/
                        }
                    }
                    catch(IOException s)
                    {
                        /*System.out.print("NBSOCK: IOException while checing for RECV flag " +s);*/
                    }

                    if(flags == 0)
                    {
                        /* No other events to pass on ... */
                        return;
                    }

                }

                /* convert to java errcodes & pass on to the application.*/
                int JErrcode = natConvertNBSocketErrorCode(Errcode);

                /*
                System.out.print("NBSOCK: "
                                + " Flag Rxed = "+flags+"("+NBSocket.Flags_hashtable.get(new Integer(flags))+")"
                                + " | Got errorcode = "+Errcode
                                + " --> " +NBSocket.Error_hashtable.get(new Integer(Errcode))
                                + " | Java Errocode = "+ Integer.toHexString(JErrcode)
                                + " | interestedFlags = "+ SocketID.interestedFlags );
                */


                /* call the event listener with the key event object */
                SocketID.listener.NBSocketCallback(SocketID, flags, JErrcode);
            }
        //[FEATURE_IP_SUPPORT_END]//
        }

        PrivateNBSocketListener(NBSocket sockObj, NBSocketListener listener, int flags)
        {
            //[FEATURE_IP_SUPPORT_START]//
            {
                /* Make sure that the object doesnt get GCed unless intended */
                this.sockObj = sockObj;
                com.nds.lang.Persistent.setPersistent(this);

                natAddNBSocketListener(this, flags, sockObj);
            }
            //[FEATURE_IP_SUPPORT_END]//
        }
    }

    private native void natAddNBSocketListener(PrivateNBSocketListener listener, int flags, NBSocket sockObj);


    /**
     * Creates an unconnected Non Blocking socket instance.
     *
     * Except connect no other operation is allowed on a newly created socket.
     * An invalid operation will throw SocketException of feature not supported.
     * @param listener      The Asynchronous socket event listener
     * @param listenerFlags A bit field of the status changes to listen for. The values are defined in
     *  NBSocketListener and should be bit-wise OR'd together.
     * @see #connect(SocketAddress)
     */
    public NBSocket(NBSocketListener listener, int listenerFlags)
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            this.listener        = listener;
            this.interestedFlags = listenerFlags;

            /*LoadErrorMap();*/

            if ((listener != null))
            {
                privateSockListener = new PrivateNBSocketListener(this, listener, listenerFlags);
            }
            else
            {
                throw new NullPointerException();
            }

            setCreated();
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Creates a NonBlocking socket and connects it to the specified port number on
     * the host.
     * Hostname could be for example "nds.com" or a dotted-quad string "x.x.x.x"
     * in IPV4 format.
     * If the specified host is <tt>null</tt> the loopback interface
     * (localhost) is selected.
     * <p></p>
     *
     * @param host
     *            the host name, or <code>null</code> or empty string for the
     *            loopback address.
     * @param port
     *            Valid port number(0 - 65535).
     *
     * @param listener      The Asynchronous socket event listener
     *
     * @param listenerFlags A bit field of the status changes to listen for. The values are defined in
     *  NBSocketListener and should be bit-wise OR'd together.
     *
     * @exception UnknownHostException
     *                if the IP address of the host could not be resolved.
     * @exception IOException
     *                if an I/O error occurs when creating the socket.
     * @exception illegalArgumentException
     *                if argument is not valid.
     *
     */
    public NBSocket(String host, int port, NBSocketListener listener, int listenerFlags) throws UnknownHostException,
            IOException,NullPointerException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            /*LoadErrorMap();*/

            if ((port < 0) || (port > 0xFFFF))
            {
                throw new IllegalArgumentException("NBSocket: port out of range:" + port);
            }

            /*
             * For empty String set loopback address, For white space throw
             * unknownHostException.
             */
            if ((host == null) || (host == ""))
            {
                this.hostName = "localhost";
            }
            else
            {
                this.hostName = host;
            }

            this.port               = port;
            this.listener           = listener;
            this.interestedFlags    = listenerFlags;

            if ((listener!=null))
            {
                privateSockListener = new PrivateNBSocketListener(this, listener, listenerFlags);
            }
            else
            {
                throw new NullPointerException();
            }

            /*
             * Create the Socket with hostname and port and Get the SocketID.
             */
            try {
                setCreated();
                NBsocketConnect(hostName, port, sockId);
                setConnected();
            }
            catch (IOException ioe)
            {
                throw ioe;
            }
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Initiates a NonBlocking connection with the server. Takes the SocketAddress
     * representing the host/port as parameter.
     * The connection status would be notified via the NBSocketListener callback
     * function.
     * <p>
     * </p>
     *
     * @param endpoint
     *            the <code>SocketAddress</code>
     * @throws IOException
     *             if an error occurs during the connection
     * @throws IllegalArgumentException
     *             if address is null
     *
     *
     */
public void connect(SocketAddress endpoint)
            throws IOException, IllegalArgumentException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (endpoint == null)
            {
                throw new IllegalArgumentException("connect: The address can't be null");
            }
            if (!isCreated())
            {
                throw new SocketException("connect: Socket does not exists");
            }
            if (isClosed())
            {
                throw new SocketException("connect: Socket is closed");
            }
            if (isConnected())
            {
                throw new SocketException("Connect: Socket already connected");
            }
            if (!(endpoint instanceof InetSocketAddress))
            {
                throw new IllegalArgumentException("Connect: Unsupported address type");
            }

            InetSocketAddress epoint = (InetSocketAddress) endpoint;

            if (epoint.isUnresolved()) {
                /*
                 * Note, this behavior is different from standard Java where an
                 * attempt to connect is made even for unresolved host
                 */
                throw new UnknownHostException("Connect: hostname is unresolved");
            }

            /*
             * Assigning the hostname and port from the address to this socket
             * instance
             */
            this.hostName = epoint.getHostName();
            this.port     = epoint.getPort();

            /*
             * Create the Socket with hostname and port and Get the SocketID.
             */
            NBsocketConnect(hostName, port, sockId);

            /*
             * In case connection fails, application should close the current socket &
             * create a fresh instance to try again.
             */
            setConnected();
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }


    private void NBsocketConnect(String hostname, int port,
            Integer sockId) throws IOException
    {
        /* Here sockId is used for maintaining sock session info.
            & "this" pointer is used for callbacks.(JNI)
        */
        //[FEATURE_IP_SUPPORT_START]//
        {
            int scErr = natNBsocketConnect(hostname, port, sockId, this, interestedFlags);

            /* IN_PROGRESS will be passed as a error via callback.
                All other errors will be thrown as a exception
            */

            if (scErr != 0) {
                resetSocketstates();
                super.throwSocketExceptions(scErr);
            }

            /*
             * Assign the SocketID exclusive for this Socket.
             */
            socketID = sockId.intValue();
        }
        //[FEATURE_IP_SUPPORT_END]//
    }


    /**
     * Closes this socket instance. No further connection is possible with this
     * instance.
     *
     * @exception IOException
     *                if an I/O error occurs when closing this socket.
     * @see #isClosed
     */

    public void close() throws IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (isClosed())
            {
                return;
            }
            /*
             * Reset the status
             */
            if (isCreated())
            {
                NBsocketClose(false);
            }
            this.closed = true;
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /*
     * This native call is used to close the Socket. The boolean flag tells about
     * the close condition whether abnormal or normal.
     */
    private void NBsocketClose(boolean closeState) throws IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        {
            int scErr = natNBSocketClose(closeState, this.socketID);
            if ( scErr != 0)
            {
                throwSocketExceptions(scErr);
            }

            /*Do not reset the socket states here. Has to be done after releasing all
            the socket resources*/
        }
        //[FEATURE_IP_SUPPORT_END]//
    }


    /*
    * This native call is used to free/reset all the Socket datastructures in
    * native.
    */
    private void NBsocketRelease() throws IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        {
            natNBSocketRelease(this.socketID, this);
            /*
             * Reset all the states to initial values.
             */
            this.listener            = null;
            this.privateSockListener = null;

            resetSocketstates();
        }
        //[FEATURE_IP_SUPPORT_END]//
    }

    /**
     * Gets the Last Error code specific to the socket instance.
     *
     * @return The error code.
     *
     */
    public int getLastError()
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            int Errcode = natGetNBSocketErrorCode(this);

            /* convert to java errcodes & pass on to the application. */
            Errcode = natConvertNBSocketErrorCode(Errcode);

            return Errcode;
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    private native int natNBsocketConnect(String hostname, int port,
            Integer socketID, NBSocket sockObj, int interestedFlags);

    private native int natConvertNBSocketErrorCode(int errCode);

    private native int natGetNBSocketErrorCode(NBSocket sockObj);

    private native int natNBSocketClose(boolean closeState, int socketID);

    private native int natNBSocketRelease(int socketID, NBSocket sockObj);


/*****************************************************************************************
*                DEBUG & TESTING
*****************************************************************************************/

    private void LoadErrorMap()
    {
        /*
        if(NBSocket.Error_hashtable.get(new Integer(0)) == null)
        {

            Error_hashtable.put ( new Integer ( 0 ), new String("E_NOERROR")) ;
            Error_hashtable.put ( new Integer ( 1 ), new String("E_ADDRNOTAVAIL")) ;
            Error_hashtable.put ( new Integer ( 2 ), new String("E_ADDRINUSE")) ;
            Error_hashtable.put ( new Integer ( 3 ), new String("E_AFNOSUPPORT")) ;
            Error_hashtable.put ( new Integer ( 4 ), new String("E_ARPFULL")) ;

            Error_hashtable.put ( new Integer ( 5 ), new String("E_BADBAUD")) ;
            Error_hashtable.put ( new Integer ( 6 ), new String("E_BADCOMMNUM")) ;
            Error_hashtable.put ( new Integer ( 7 ), new String("E_BADDEVICE")) ;
            Error_hashtable.put ( new Integer ( 8 ), new String("E_BADIFACE")) ;
            Error_hashtable.put ( new Integer ( 9 ), new String("E_BADMASK")) ;

            Error_hashtable.put ( new Integer ( 10 ), new String("E_BADRESP")) ;
            Error_hashtable.put ( new Integer ( 11 ), new String("E_CONNREFUSED")) ;
            Error_hashtable.put ( new Integer ( 12 ), new String("E_DESTADDREQ")) ;
            Error_hashtable.put ( new Integer ( 13 ), new String("E_DESTUNREACH")) ;
            Error_hashtable.put ( new Integer ( 14 ), new String("E_FAULT")) ;

            Error_hashtable.put ( new Integer ( 15 ), new String("E_IFACECLOSED")) ;
            Error_hashtable.put ( new Integer ( 16 ), new String("E_IFACEFULL")) ;
            Error_hashtable.put ( new Integer ( 17), new String("E_IFACEOPENFAIL")) ;
            Error_hashtable.put ( new Integer ( 18 ), new String("E_INPROGRESS")) ;
            Error_hashtable.put ( new Integer ( 19 ), new String("E_INVAL")) ;

            Error_hashtable.put ( new Integer ( 20 ), new String("E_ISCONN")) ;
            Error_hashtable.put ( new Integer ( 21 ), new String("E_MCASTFULL")) ;
            Error_hashtable.put ( new Integer ( 22 ), new String("E_MCASTNOTFOUND")) ;
            Error_hashtable.put ( new Integer ( 23 ), new String("E_MFILE")) ;
            Error_hashtable.put ( new Integer ( 24 ), new String("E_NETDOWN")) ;

            Error_hashtable.put ( new Integer ( 25 ), new String("E_NETUNREACH")) ;
            Error_hashtable.put ( new Integer ( 26 ), new String("E_NOPKTS")) ;
            Error_hashtable.put ( new Integer ( 27 ), new String("E_NOPROTOOPT")) ;
            Error_hashtable.put ( new Integer ( 28 ), new String("E_NOTCONN")) ;
            Error_hashtable.put ( new Integer ( 29 ), new String("E_NOTINITIALIZED")) ;

            Error_hashtable.put ( new Integer ( 30 ), new String("E_NOTSOCK")) ;
            Error_hashtable.put ( new Integer ( 31 ), new String("E_NUMDEVICE")) ;
            Error_hashtable.put ( new Integer ( 32 ), new String("E_OPNOTSUPPORT")) ;
            Error_hashtable.put ( new Integer ( 33 ), new String("E_OUTPUTFULL")) ;
            Error_hashtable.put ( new Integer ( 34 ), new String("E_PROBEFAIL")) ;

            Error_hashtable.put ( new Integer ( 35 ), new String("E_RENTRANT")) ;
            Error_hashtable.put ( new Integer ( 36 ), new String("E_RTNOTFOUND")) ;
            Error_hashtable.put ( new Integer ( 37 ), new String("E_RTFULL")) ;
            Error_hashtable.put ( new Integer ( 38 ), new String("E_RSCINITFAIL")) ;
            Error_hashtable.put ( new Integer ( 39 ), new String("E_SHUTDOWN")) ;

            Error_hashtable.put ( new Integer ( 40 ), new String("E_TIMEDOUT")) ;
            Error_hashtable.put ( new Integer ( 41 ), new String("E_TNOSUPPORT")) ;
            Error_hashtable.put ( new Integer ( 42 ), new String("E_WOULDARP")) ;
            Error_hashtable.put ( new Integer ( 18 ), new String("E_WOULDBLOCK")) ;
            Error_hashtable.put ( new Integer ( 50 ), new String("E_PERM")) ;

            Error_hashtable.put ( new Integer ( 51 ), new String("E_NOENT")) ;
            Error_hashtable.put ( new Integer ( 52 ), new String("E_IO")) ;
            Error_hashtable.put ( new Integer ( 53 ), new String("E_NXIO")) ;
            Error_hashtable.put ( new Integer ( 54 ), new String("E_BADF")) ;
            Error_hashtable.put ( new Integer ( 55 ), new String("E_ACCESS")) ;
            Error_hashtable.put ( new Integer ( 56 ), new String("E_NODEV")) ;
        }

        if(NBSocket.Flags_hashtable.get(new Integer(0x0001)) == null)
        {
            Flags_hashtable.put(new Integer ( 0x0001 ), new String("NBSOCKET_CONNECTION_COMPLETED")) ;
            Flags_hashtable.put(new Integer ( 0x0002 ), new String("NBSOCKET_ACCEPT")) ;
            Flags_hashtable.put(new Integer ( 0x0004 ), new String("NBSOCKET_RECV")) ;
            Flags_hashtable.put(new Integer ( 0x0008 ), new String("NBSOCKET_RECV_OOB")) ;
            Flags_hashtable.put(new Integer ( 0x0010 ), new String("NBSOCKET_SEND_COMPLETED")) ;
            Flags_hashtable.put(new Integer ( 0x0020 ), new String("NBSOCKET_REMOTE_CLOSE")) ;
            Flags_hashtable.put(new Integer ( 0x0040 ), new String("NBSOCKET_SOCKET_ERROR")) ;
            Flags_hashtable.put(new Integer ( 0x0080 ), new String("NBSOCKET_RESET")) ;
            Flags_hashtable.put(new Integer ( 0x0100 ), new String("NBSOCKET_CLOSE_COMPLT")) ;
            Flags_hashtable.put(new Integer ( 0x0200 ), new String("NBSOCKET_WRITE_READY")) ;
        }
        */
     }

}
/*****************************************************************************************/

