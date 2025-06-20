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
*  Task/Module Name    :  java.net.NoRouteToHostException.java class
*  File Name           :  NoRouteToHostException.java
*  Author              :  Amit Sharma
*  Originated          :  22rd Nov 2006
*  Description         :  This file contains Socket related Exceptions. 
*     
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.0  $$Author:   amits  $$Date:   Nov 26 2006 22:06:26  $
*
******************************************************************************/

package java.net;

/**
 * Thrown if an error occurs during socket try to connect to remote host.
 */

public class NoRouteToHostException extends SocketException {
    /**
     * Constructs a new NoRouteToHostException.
     */
    
	public NoRouteToHostException() {}
    /**
     * Constructs a new NoRouteToHostException with the specified message.
     * @param msg - the message.
     */
    public NoRouteToHostException(String msg) {
	super(msg);
    }

}
