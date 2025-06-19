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
*  Task/Module Name    :  java.net.InetSocketAddress class
*  File Name           :  InetSocketAddress.java
*  Author              :  Amit Sharma
*  Originated          :  3rd Oct 2006
*  Description         :  This class implements a Socket Address, that holds
*                         the hostname and port number
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.3  $$Author:   amits  $$Date:   Jan 05 2007 16:40:08  $
*
******************************************************************************/

package java.net;

import java.lang.IllegalArgumentException;
import com.nds.core.FeatureNotSupportedException;

/**
 * The class represents a Socket address, that holds the host and port number.
 * The host could given as an IP address or as hostname.  If the hostname is
 * specified instead of IP, the system will try to resolve the same.
 *
 * @see java.net.Socket
 */
public class InetSocketAddress extends SocketAddress {

    /* The hostname of the Socket Address */
    private String hostname = null;

    /* The port number of the Socket Address */
    private int port;

    /* Flag to indicate whether hostName is a valid IP address */
    private boolean isUnresolved = true;

    /* The IP address in long format */
    private int addr = 0;

    /* For Feature diversity */
    public static final boolean featureEnabled = true;


    /**
     * Creates a Socket address instance <BR>
     *
     * <p>
     * If the hostname is specified instead of IP, the system will try to
     * resolve the same. In case of failure the address will be marked as
     * <I>unresolved</I>.
     * <P>
     *
     * @param hostname
     *            Valid host name, "" or "localhost"
     * @param port
     *            Valid port number, a value between 0 and 65535
     *
     * @throws IllegalArgumentException
     *            If the port parameter is outside the valid range or if the
     *            hostname parameter is <TT>null</TT>.
     *
     */
    public InetSocketAddress(String hostname, int port)
            throws IllegalArgumentException {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (port < 0 || port > 0xFFFF) {
                throw new IllegalArgumentException("InetSocketAddress: port out of range:" + port);
            }
            if (hostname == null ) {
                throw new IllegalArgumentException("InetSocketAddress: hostname can't be null");
            }
            if (hostname == "") {
                hostname = "localhost";
            }

        /*
         * Get the resolve address If the Host name is not resolved then just
         * set the unresolved flag.
         * UnknownHostException is not thrown.
         */

        this.addr = getAddressByName(hostname);

        /*
         * Store only the host name part of the address o.w. getHostName()
         * will be returning whole string which is not desirable. Modify
         * checkTextureAddress(String hostname) function to get it done.
         */
            this.hostname = hostname;
            this.port = port;
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Gets the port number.
     *
     * @return the port number.
     */
    public final int getPort() {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            return this.port;
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Gets the hostname.
     * <p><BOLD>NOTE:<br>
     * The hostname validity(resolved or not)need to check.</BOLD> </p>
     * @see #isUnresolved
     *
     * @return the hostname.
     */
    public final String getHostName() {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            return this.hostname;
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Returns the status of name resolution, if the hostname was used for
     * creating this instance.
     *
     * @return <code>true</code> if the hostname was not resolved successfully
     *         to a valid IP address.
     */
    public final boolean isUnresolved() {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            return this.isUnresolved;
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /**
     * Returns the hostname and port number as a string in the format
     * "hostname:port"
     *
     * @return String representation of this address. IP format(x.x.x.x) of address will be
     * returned only if hostname is resolved.
     */
    public String toString() {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            if (this.addr > 0) {
                return (this.hostname + "/" + getIPString(this.addr) + ":" + this.port);
            }
            return (this.hostname + ":" + this.port);
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /*
     * Convert the int address value to IPV4 address format.
     */
    private String getIPString(int address) {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            return ((address >> 24) + "." + ((address & 0x00FF0000) >> 16) + "."
                    + ((address & 0x0000FF00) >> 8) + "." + ((address & 0x000000FF) & 0x000000FF));
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /*
     * This function returns IP address for this host name. If this hostname is
     * valid it will set the isUnresolved = false and int address will be
     * returned else 0 will be returned. No UnknownHostException is thrown.
     */

    private int getAddressByName(String hostname) {
        //[FEATURE_IP_SUPPORT_START]//
        if(featureEnabled)
        {
            /* If hostname is not resolved then address value will be zero.*/
            int scErr = 0;
            /*
             * This Integer Object will be filled by the native call.
             * if addess is not resolved then 0 will be returned.
             */
            Integer address = new Integer(0);

            scErr = natGetAddrsByName(hostname, address);
            if (scErr != 0) {
                this.isUnresolved = true;
            } else {
                this.isUnresolved = false;
            }
            return address.intValue();
        }else
        //[FEATURE_IP_SUPPORT_END]//
        {
            throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_SOCKET);
        }
    }

    /*
     * The hostname resolution is done in the native code if DNS is successful
     * then isUnresolved is set to false else the address value will be zero.
     * Currently any error will be treated as hostname unresolved.
     */
    private native int natGetAddrsByName(String hostname,Integer address);
}


