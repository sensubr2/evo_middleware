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
*  Task/Module Name    :  java.net.Socket.java class
*  File Name           :  Socket.java
*  Author              :  Amit Sharma
*  Originated          :  3rd Oct 2006
*  Description         :  This class specifies TCP Socket client
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.5  $$Author:   amits  $$Date:   Jan 17 2007 15:13:08  $
*
******************************************************************************/

package java.net;

import java.io.InputStream;
import java.io.OutputStream;
import java.io.IOException;
import java.lang.IllegalArgumentException;
import com.nds.core.FeatureNotSupportedException;

/**
 * This class provides client socket functionality.
 *
 * <p>
 * @see java.net.InetSocketAddress
 * </p>
 */

public class Socket {
    /*
     * IMPORTANT: These error codes must be in sink with the api_soc.h errors. To
     * be moved to interface if further features are added
     */

    /****************************************************************************************** */
    /* General Errors */
    /****************************************************************************************** */

    /**
    * An exception code to signal that an error has occured
    */
    /* Error code must remain same as ERROR */
    public static final int SOCKET_ERROR_UNKNOWN = 0xFFFF;

    /**
     * An exception code to signal that the arguments are incorrect for Socket
     * related operations
     */
    public static final int SOCKET_ERROR_INVALID_PARAM = 0x4002;

    /**
     * An exception code to signal that the requested operation is not supported
     * by this Socket implementation
     */
    public static final int SOCKET_ERROR_FEATURE_NOT_SUPPORTED = 0x4003;

    /**
     * An exception code to signal that the requested operation is failed
     */
    public static final int SOCKET_ERROR_OPERATION_FAILED = 0x4004;


    /** **************************************************************************************** */
    /* Network Related Errors */
    /** **************************************************************************************** */

    /**
     * An exception code to signal that no Ethernet connection is available for
     * Socket Interface
     */
    public static final int SOCKET_ERROR_NO_NETWORK_CONN = 0x4011;

    /**
     * An exception code to signal that the operation is aborted because of time
     * out for Socket related operations
     */
    /* Signals that the operation is aborted because of timeout (E_TIMEDOUT) */
    public static final int SOCKET_ERROR_OPERATION_TIMEOUT = 0x4012;

    /**
     * An exception code to signal that the IP address of host could not be
     * determined for Socket related operations
     */
    public static final int SOCKET_ERROR_UNKNOWN_HOST_ADDR = 0x4013;

    /**
     * An exception code to signal that the port number of host is not avaliable
     * for Socket related operations
     */
    public static final int SOCKET_ERROR_PORT_NOT_AVALABLE = 0x4014;

    /**
     * An code to signal that operation is in progress (non-blocking mode)
     */
    /* public static final int SOCKET_OPERATION_INPROGRESS = 0x4015;*/

    /** **************************************************************************************** */
    /* Socket Operation related Errors */
    /** **************************************************************************************** */

    /**
     * An exception code to signal that the operation is not valid for Socket
     * related operations
     */
    public static final int SOCKET_ERROR_INVALID_OPERATION = 0x4021;

    /**
     * An exception code to signal that an error occurred while attempting to
     * connect a socket to a remote address and port.
     */
    public static final int SOCKET_ERROR_CONNECT = 0x4022;

	/**
	 * An exception code to signal that the connection was refused by the
	 * server.
	 */
    public static final int SOCKET_ERROR_CONN_REFUSED = 0x4023;

    /*
     ********* End of Socket Errors**********************************
     */

    /*
     * Various states of this socket.
     */
    private boolean created = false;

    private boolean connected = false;

    boolean closed = false;

    /*
     * The Socket Descriptor Object. This will be unique for one Socket Object
     * and passed to each native call associated to Socket. Each socketID helps
     * to distinguish different Socket uniquely at native. If we uses
     * Socket()[empty constractor]->it will set flag created but SocketID will
     * be retrived from native Connect call.<BR>
     * If the SocketID is retrived in another constructor that is
     * Socket(hostname,port)then no need to call Connect.<BR>
     * <BR>
     * Means need to call these APIs in following way.<BR>
     * 1. Socket()[empty Constractor only]->Connect()[any]-> read() or write()->
     * close().
     * 2. Socket(hostname,port)-> read() or write()-> close().
     */

    /*
     * This Integer Object is used to fill SocketID from native at the time of
     * Socket creation.
     */
    Integer sockId = new Integer(0);

    /*
     * Keep this socId as a reference to all the native calls.
     */
    int socketID = sockId.intValue();

    /**
     * The IP address of the remote end of this socket.
     */
    protected String hostName;

    /**
     * The port number on the remote host to which this socket is connected.
     */
    protected int port;

    /*
     * This variable is used to refer read time out value.
     */

    private int rdTimeOutVal  = 0;

    /* For Feature diversity */
    public static final boolean featureEnabled = true;

    /**
     * Creates an unconnected socket instance.
     *
     * Except connect no other operation is allowed on a newly created socket.
     * An invalid operation will throw SocketException of feature not supported.
     *
     * @see #connect(SocketAddress, int)
     */
    public Socket()
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            setCreated();
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Creates a stream socket and connects it to the specified port number on
     * the host.
     * <p>
     * hostname could be for example "nds.com" or a dotted-quad string "x.x.x.x"
     * in IPV4 format.
     * <P>
     * If the specified host is <tt>null</tt> the loopback interface
     * (localhost) is selected.
     * </p>
     *
     * @param host
     *            the host name, or <code>null</code> or empty string for the
     *            loopback address.
     * @param port
     *            Valid port number(0 - 65535).
     *
     * @exception UnknownHostException
     *                if the IP address of the host could not be resolved.
     * @exception IOException
     *                if an I/O error occurs when creating the socket.
     * @exception illegalArgumentException
     *                if argument is not valid.
     *
     */

    public Socket(String host, int port) throws UnknownHostException,
            IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if ((port < 0) || (port > 0xFFFF))
            {
                throw new IllegalArgumentException("Socket: port out of range:" + port);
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
            this.port = port;
            /*
             * Create the Socket with hostname and port and Get the SocketID.
             */
            try {

                setCreated();
                socketConnect(hostName, port, 0, sockId);

                /*
                 * No need to call connect() expecitily as hostname and port is
                 * already there to connect.
                 */
                setConnected();
            }
            catch (IOException ioe)
            {
                //resetSocketstates();
                throw ioe;
            }
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }


    /**
     * Establishes connection with the server.
     * <p>
     * <BOLD>NOTE:<br>
     * If you try to connect multiple times and server refuses connection STD
     * java throws <br>
     * "ConnectException Connection refused: connect" first time try to call
     * connect<br>
     * "SocketException Socket operation on nonsocket: connect" if again try to
     * call connect <br>
     * where in this case always ConnectException Connection refused: connect
     * thrown. </BOLD>
     * </p>
     *
     * @param endpoint
     *            the <code>SocketAddress</code>
     * @throws IOException
     *             if an error occurs during the connection
     * @throws IllegalArgumentException
     *             if endpoint is null
     *
     * @see #connect(SocketAddress, timeOut)
     */
    public void connect(SocketAddress endpoint) throws IOException,
            IllegalArgumentException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            connect(endpoint, 0);
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }


    /**
     * Establishes connection with the server. Takes the SocketAddress
     * representing the host/port as parameter, along with a timeout value.
     * <p>
     * <BOLD>NOTE:<br>
     * If an application tries to connect multiple times and server refuses connection.
     * </BOLD>
     * </p>
     *
     * @param endpoint
     *            the <code>SocketAddress</code>
     * @param timeout
     *            the timeout value in milliseconds.
     *            If zero means infinite timeout.
     * @throws IOException
     *             if an error occurs during the connection
     * @throws SocketTimeoutException
     *             if timeout expires before connecting
     * @throws IllegalArgumentException
     *             if address is null
     *
     * @see #connect(SocketAddress)
     * @see #setSoTimeout(int)
     *
     */
    public void connect(SocketAddress endpoint, int timeout)
            throws IOException, IllegalArgumentException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (endpoint == null)
            {
                throw new IllegalArgumentException("connect: The address can't be null");
            }
            if (timeout < 0 || timeout > Integer.MAX_VALUE)
            {
                throw new IllegalArgumentException("connect: Invalid timeout specified");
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
            this.port = epoint.getPort();

            /*
             * Create the Socket with hostname and port and Get the SocketID.
             */
            socketConnect(hostName, port, timeout, sockId);
            /*
             * The setCreated() is already done in Socket().
             */
            setConnected();
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Queries the remote port to which this socket is connected.
     *
     * @return the remote port number to which this socket is linked, or 0 if
     *         the socket is not yet connected.
     *
     * @see #getLocalPort()
     */
    public int getPort()
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (!isConnected())
            {
                return 0;
            } else {
                /*
                 * Remote port will be this.port( Requested port) if not connected
                 * then return 0.
                 */
                return natSocketGetPeerPort(this.socketID);
            }
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Queries the local port to which this socket is bound.
     *
     * @return the local port number or -1 if the socket is not bound yet.
     *
     * @see #getPort()
     */
    public int getLocalPort()
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (isConnected())
            {
                /*
                 * This port is port to which the server is bounded if not connected
                 * return -1.
                 */
                return natSocketGetLocalPort(this.socketID);
            }
            return -1;
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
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
            if (this.created)
            {
                socketClose(false);
            }
            this.closed = true;
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Returns an input stream for this socket.<br>
     * If Input stream is closed Socket is also treated as closed.
     *
     * @see #close()
     *
     * @return an input stream for reading data from this socket.
     * @exception IOException
     *                if an I/O error occurs when creating the input stream, the
     *                socket is not connected.
     *
     */
    public InputStream getInputStream() throws IOException
    {
        if (isClosed())
        {
            throw new SocketException("InputStream: Socket is closed");
        }
        if (!isConnected())
        {
            throw new SocketException("InputStream: Socket is not connected");
        }

        if (inStream == null)
        {
            this.inStream = new MyInputStream();
        }
        return inStream;
    }

    /*
     * Reference for the InputStream
     */
    private InputStream inStream = null;

    /*
     * This class implements methods of the InputStream class.
     *
     */
    private class MyInputStream extends InputStream {
        /*
         * Temp buffer to read single byte from java.
         */
        private byte tempByte[];

        /*
         * Native call to read. Max data upto rd.length.
         */
        private native int natSocketRead(byte[] rd, int offset, int length, int socketID, Object bytesRead );

        /*
         * Native call to get total number of available data to read.
         */
        private native int natSocketReadAvailable(int socketID);

        /*
         * returns the value read from native or -1 as End of data.
         */
        public int read() throws IOException
        {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                tempByte = new byte[1];
                int rn = read(tempByte, 0, 1);
                if (rn <= 0)
                {
                    return -1;
                }
                return tempByte[0] & 0xff;
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * Reads byte by byte, returns -1 for End of data.
         */
        public int read(byte[] rd) throws IOException
        {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                return read(rd, 0, rd.length);
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * It will read as rd[offset] to rd[offset+length] upto rd[rd.length-1]
         * max.
         */
        public int read(byte[] rd, int offset, int length) throws IOException {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {

                if (Socket.this.isClosed())
                {
                    throw new IOException("Read :Socket is closed");
                }
                if (!isConnected())
                {
                    throw new SocketException("Read : Socket is not connected");
                }

                if (rd == null)
                {
                    throw new NullPointerException();
                }
                else if ((offset < 0) || (offset > rd.length) || (length < 0)
                        || ((offset + length) > rd.length)
                        || ((offset + length) < 0)) {
                    throw new IndexOutOfBoundsException();
                } else if (length == 0) {
                    return 0;
                }

                /*
                 * If bytes read = -1 --> EOF
                                   >0 --> bytes read

                   netRdStatus returns 0 --> success
                                       >0 -->failure
                 */
                int netRdStatus = -1;
                Integer bytesRead = new Integer(0);

                netRdStatus = natSocketRead(rd, offset, length, Socket.this.socketID, bytesRead);

                /*
                 * if netRdStatus is != 0, error in read, raise IOException.
                 */
                if (netRdStatus != 0)
                {
                    throwSocketExceptions(netRdStatus);
                }

                return bytesRead.intValue();
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * To get the number of bytes to read from native. -1 means error and
         * throw Exception. 0 mean data is not available. < 0 means data
         * available to read.
         */
        public int available() throws IOException {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                if (Socket.this.isClosed())
                {
                    throw new IOException("InputStream :Socket is closed");
                }
                if (!isConnected())
                {
                    throw new SocketException(
                            "InputStream : Socket is not connected");
                }
                int rdAvail = natSocketReadAvailable(Socket.this.socketID);
                /*
                 * If returns -1 means Error in determining
                 */

                if (rdAvail == -1)
                {
                    throw new IOException("InputStream : available data to read cann't determine");
                }
                return rdAvail;
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }


        /*
         * Closes a socket.
         */
        public void close() throws IOException
        {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                if (Socket.this.isClosed()) {
                    /* Don't throw Exception for already closed Socket.*/
                    return;
                }
                if (!isConnected()) {
                    throw new SocketException("InputStream : Socket is not connected");
                }
                Socket.this.close();
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

    }

    /**
     * Returns an output stream for this socket connection.<br>
     * Once closed Socket is also treated as closed.
     *
     * @see #close()
     *
     * @return an output stream for writing to this socket.
     * @exception IOException
     *                if an I/O error occurs when creating the output stream or
     *                if the socket is not connected.
     *
     */
    public OutputStream getOutputStream() throws IOException {
 
           if (isClosed())
            {
                throw new IOException("OutputStream: Socket is closed");
            }
            if (!isConnected())
            {
                throw new SocketException("OutputStream: Socket is not connected");
            }

            outStream = new MyOutputStream();

            return outStream;
    }

    /*
     * Reference for the OutputStream.
     */
    private OutputStream outStream = null;

    /*
     * This class implements methods of the OutputStream class.
     */
    private class MyOutputStream extends OutputStream {
        /*
         * This native call writes to the native with wb[off] to wb[off+len-1].
         */
        private native int natSocketwrite(byte[] wb, int off, int len, int socketID);

        /*
         * This call used to flash the input data to native.
         */
        private native int natSocketflush(int socketID);

        /*
         * Writes int value to the socket.
         */
        public void write(int wb) throws IOException
        {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                byte buff[] = new byte[1];
                /* Code consistent with Print */
                if (wb <= 0xff)
                {
                    buff[0] = (byte) (wb & 0xFF);
                }
                else
                {
                    if (wb < 0xDC00 || wb >= 0xE000)
                    {
                        /* valid unicode but not valid 8859-1 or ASCII convert to ?*/
                        buff[0] = 0x3F;
                    }
                }
                write(buff, 0, 1);
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * Writes byte array to the Socket.
         */
        public void write(byte wb[]) throws IOException
        {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                write(wb, 0, wb.length);
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * Writes wb[off] as the first byte and wb[off+len-1] as the last byte.
         */
        public void write(byte[] wb, int off, int len) throws IOException {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                if (isClosed())
                {
                    throw new IOException("OutputStream: Socket is closed");
                }
                if (!isConnected())
                {
                    throw new SocketException(
                            "OutputStream: Socket is not connected");
                }
                if (wb == null)
                {
                    throw new NullPointerException();
                }
                else if ((off < 0) || (off > wb.length) || (len < 0)
                        || ((off + len) > wb.length) || ((off + len) < 0))
                {
                    throw new IndexOutOfBoundsException();
                }
                else if (len == 0) {
                    throw new IOException("Write: buffer length is zero ");
                }
                /*
                    scErr = 0 --> success, else failure
                */
                int scErr = natSocketwrite(wb, off, len, socketID);

                /*
                 * if scErr is != 0, error in write, raise IOException.
                 */
                if (scErr != 0)
                {
                    throwSocketExceptions(scErr);
                }
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * Flush the data to the native.
         */
        public void flush() throws IOException
        {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                if (isClosed())
                {
                    throw new IOException("OutputStream: Socket is closed");
                }
                if (!isConnected())
                {
                    throw new SocketException("OutputStream: Socket is not connected");
                }
                /*
                 * Error status from native call.
                 */
                int scErr = natSocketflush(socketID);

                if (scErr != 0) {
                    throw new IOException("OutputStream: Error in flush");
                }
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }

        /*
         * Once OutputStram is closed then Socket can't be used further.
         */
        public void close() throws IOException {
            //[FEATURE_IP_SUPPORT_START]//
            if(featureEnabled)
            {
                if (isClosed())
                {
                    /* Don't throw Exception for already closed Stream.*/
                    return;
                }
                if (!isConnected()) {
                    throw new SocketException("OutputStream: Socket is not connected");
                }
                Socket.this.close();
            }
            else
            //[FEATURE_IP_SUPPORT_END]//
            {
                throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
            }
        }
    }

    /*
     * States that Socket is created successfully.
     */
    void setCreated() {
        created = true;
    }

    /*
     * states that Socket is connected successfully.
     */
    void setConnected() {
        connected = true;
    }

    /**
     * Returns true if Socket is created.
     */
    boolean isCreated() {
        return created;
    }

    /**
     * Returns the closed state of the socket.
     *
     * @return true if the socket has been closed
     * @see #close()
     */
    protected boolean isClosed() {
        return closed;
    }

    /**
     * Returns the connection state of the socket.
     *
     * @return true if the socket successfuly connected to a server
     * @see #connect(SocketAddress)
     */
    protected boolean isConnected() {
        return connected;
    }

    /**
     *  Set timeout value for InputStream, in milliseconds.
     *  A read() call for this Socket will block for only this amount of time.
     *
     * @param timeout the specified timeout, in milliseconds.
     *        A timeout of zero is interpreted as an infinite timeout.
     *
     * @exception SocketTimeoutException If the timeout expires.
     * @exception SocketException if there is an error in Socket operations.
     * @exception illegalArgumentException if time out value is improper.
     *
     * @see #getSoTimeout()
     * @see #connect(SocketAddress, int)
     */
    public void setSoTimeout(int timeout) throws SocketException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (isClosed())
            {
                throw new SocketException("Socket is closed");
            }
            if (timeout < 0 || timeout > Integer.MAX_VALUE)
            {
                throw new IllegalArgumentException("Invalid timeout specified");
            }

            this.rdTimeOutVal = timeout;

            /* native call for Read operation time out value */
            netSetSoTimeout(timeout, socketID);
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Returns time out value for the read() method of InputStream.
     * if 0 returns means timeout of infinity.
     *
     * @return the timeout value for the read operation.
     * @exception SocketException if there is an error in Socket operations.
     *
     * @see #setSoTimeout(int)
     */
    public int getSoTimeout() throws SocketException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (isClosed())
            {
                throw new SocketException("Socket is closed");
            }

            return this.rdTimeOutVal;
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }


    /*
     * Reset all states if socket is closed.
     */
    void resetSocketstates() throws SocketException {

        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            this.hostName = null;
            this.port = 0;
            this.inStream = null;
            this.outStream = null;
            this.created = false;
            this.connected = false;
            this.closed = false;
            this.socketID = 0;
            this.rdTimeOutVal = 0;
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /***************************************************************************
     * Native Definations
     *
     **************************************************************************/

    /*
     * Native Call to create new Socket Get the SocId as a SocketDiscriptor
     * assign it to SocketID, need to pass with each native call. Throws
     * Exception if any error while creating socket
     */

    private void socketConnect(String hostname, int port, int timeout,
            Integer sockId) throws IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            int scErr = natsocketConnect(hostname, port, timeout, sockId);

            if (scErr != 0) {
                resetSocketstates();
                throwSocketExceptions(scErr);
            }
            /*
             * Assign the SocketID excelusive for this Socket.
             */
            this.socketID = sockId.intValue();
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    private native int natsocketConnect(String hostname, int port, int timeout,
            Integer socketID);

    /*
     * throwConnectionExceptions throws native connection related errors
     */
    void throwSocketExceptions(int errorCode) throws IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            switch (errorCode)
            {
                case Socket.SOCKET_ERROR_INVALID_PARAM:
                    throw new IllegalArgumentException("Socket: Invalid parameters");

                    // Connection related.
                case Socket.SOCKET_ERROR_CONNECT:
                    throw new ConnectException("Connection error or reset");
                case Socket.SOCKET_ERROR_CONN_REFUSED:
                    throw new ConnectException("Connect: Connection request refused by the server");

                    // NoRouteToHostException
                case Socket.SOCKET_ERROR_NO_NETWORK_CONN:
                    throw new NoRouteToHostException("Socket: Network connection is not available");

                    // Time out related.
                case Socket.SOCKET_ERROR_OPERATION_TIMEOUT:
                    throw new SocketTimeoutException("Socket: Operation failed due to timeout");

                    //  UnknownHostException
                case Socket.SOCKET_ERROR_UNKNOWN_HOST_ADDR:
                    throw new UnknownHostException("Socket: Unknown Host address");

                    // SocketException
                case Socket.SOCKET_ERROR_PORT_NOT_AVALABLE:
                    throw new SocketException("Socket: Port not available");
                case Socket.SOCKET_ERROR_FEATURE_NOT_SUPPORTED:
                    throw new SocketException("Socket: feature not supported");
                case Socket.SOCKET_ERROR_INVALID_OPERATION:
                    throw new SocketException("Socket: invalid operation");
                case Socket.SOCKET_ERROR_OPERATION_FAILED:
                    throw new SocketException("Socket: operation failed");
                /*case Socket.SOCKET_OPERATION_INPROGRESS:
                    throw new SocketException("Socket: operation in progress");*/

                    // error unknown
                case Socket.SOCKET_ERROR_UNKNOWN:
                default:
                    throw new SocketException("Socket: Socket error unknown");
            }
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

   /*
     * This native call is used to free/reset all the Socket datastructures in
     * native. The boolean flag tells about the close condition whether abnormal
     * or narmal.
     */
    private void socketClose(boolean closeState) throws IOException
    {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            int scErr = natSocketClose(closeState, this.socketID);
            if ( scErr != 0)
            {
                throwSocketExceptions(scErr);
            }
            /*
             * Reset all the states to initial values.
             */
            resetSocketstates();
        }
        else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    private native int natSocketClose(boolean closeState, int socketID);

    /*
     * Returns the local port number or -1,if the socket is not bound yet.
     */
    private native int natSocketGetLocalPort(int socketID);

    /*
     * Returns remote port number to which this socket is linked, or 0 if the
     * socket is not yet connected.
     */
    private native int natSocketGetPeerPort(int socketID);

    /*
     * Set the read operation timeout value for this Socket object.
     */
    private native void  netSetSoTimeout(int timeout, int socketID);
}

