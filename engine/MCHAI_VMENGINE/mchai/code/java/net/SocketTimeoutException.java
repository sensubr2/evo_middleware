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
*  Task/Module Name    :  java.net.SocketException.java class
*  File Name           :  SocketTimeOutException.java
*  Author              :  Amit Sharma
*  Originated          :  3rd Oct 2006
*  Description         :  This file contains various Socket related Exceptions. 
*     
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.0  $$Author:   nishanthcv  $$Date:   Oct 26 2006 19:30:08  $
*
******************************************************************************/

package java.net;


/**
 * Signals that a timeout has occurred on a socket operation.
 */

public class SocketTimeoutException extends java.io.IOException {

    /**
     * Constructs a new SocketTimeoutException with a message.
     * @param msg the detail message
     */
    public SocketTimeoutException(String msg) {
	    super(msg);
    }

    /**
     * Construct a new SocketTimeoutException.
     */
    public SocketTimeoutException() {}
}
