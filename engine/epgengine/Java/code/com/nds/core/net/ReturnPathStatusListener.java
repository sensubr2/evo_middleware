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
*  Project Name        :  VmEngine
*  Task/Module Name    :  com.nds.core.net.ReturnPathStatusListener
*  File Name           :  ReturnPathStatusListener.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CoulS  $$Date:   Nov 08 2002 15:33:00  $
*
******************************************************************************/

package com.nds.core.net;


/**
 * This interface describes a callback object for use in the <code>ReturnPathConnection</code>
 * class. This callback is invoked when a change in network status occurs.
 */
public 
interface ReturnPathStatusListener
{
	/**
     * No Error 
     */
	final public static byte  RETURNPATH_FAULT_NONE = 0;
	
	/**
	* Failed trying to configure the interface
	*/
	final public static byte  RETURNPATH_FAULT_CONFIG = 1;

	/**
	* Failed attaching the interface to RTIP
    */
	final public static byte  RETURNPATH_FAULT_INTERFACE = 2;   

	/**
	* Failed running the login script
	*/
	final public static byte  RETURNPATH_FAULT_SCRIPT = 3;  

	/**
	* Failed trying to set PPP options
	*/
	final public static byte  RETURNPATH_FAULT_PPP_SETTING = 4;  

	/**
	* Failed actually talking PPP to the host
	*/
	final public static byte  RETURNPATH_FAULT_PPP_OPEN=5;   

	/**
	* Failed getting the modem to dial
	*/	
	final public static byte  RETURNPATH_FAULT_DIALLING=6;   

	/**
	* Failed retrieving an HTTP page
	*/	
	final public static byte  RETURNPATH_FAULT_HTTP=7;   

	/**
	* Failed while connecting
	*/	
	final public static byte  RETURNPATH_FAULT_CONNECTING=8;

	/**
	* Failed while disconnecting
	*/	
	final public static byte  RETURNPATH_FAULT_DISCONNECTING=9;

	/**
	* Dropped or disconnected.
	*/
	final public static byte  RETURNPATH_FAULT_LINK_DROPPED=10;


/***********************************************************************************************************************************/
	/* Error Fault */
/***********************************************************************************************************************************/

	/**
	* No Error
	*/
	final public static byte  RETURNPATH_NO_ERROR = 0;

	/**
	* PPP failed IP negotiation
	*/	
	final public static byte  RETURNPATH_ERR_FAILED_IPCP = 1;

	/**
	* PPP failed LCP negotiation
	*/
	final public static byte  RETURNPATH_ERR_FAILED_LCP = 2;

	/**
	* Failed to get interface info
	*/
	final public static byte  RETURNPATH_ERR_FAILED_INFO = 3;

	/**
	* Failed to alter route table
	*/
	final public static byte  RETURNPATH_ERR_FAILED_ROUTE = 4;

	/**
	* Tried to open interface before configuring it
	*/
	final public static byte  RETURNPATH_ERR_NOT_CONFIGURED = 5;

	/**
	* RTIP internal error
	*/
	final public static byte  RETURNPATH_ERR_INTERNAL = 6;

	/**
	* Tried to set a bad option
	*/
	final public static byte  RETURNPATH_ERR_BAD_OPTION = 7; 

	/**
	* Tried to open Interface other than RS232/PSTN/Ethernet
	*/
	final public static byte  RETURNPATH_ERR_UNKNOWN_IF = 8;

	/**
	* Returnpath already in use
	*/
	final public static byte  RETURNPATH_ERR_BUSY_LINE = 9;

	/**
	* Modem plugged in but exchange has problems
	*/
	final public static byte  RETURNPATH_ERR_NO_DIAL_TONE = 10;   

	/**
	* No modem at the other end
	*/
	final public static byte  RETURNPATH_ERR_NO_CARRIER = 11; 

	/**
	* Returnpath unable to connect
	*/
	final public static byte  RETURNPATH_ERR_UNABLE_TO_CONNECT = 12;   

	/**
	* Modem is busy
	*/
	final public static byte  RETURNPATH_ERR_BUSY_MODEM = 13;   

	/**
	* Resetting the modem fails to make it behave
	*/
	final public static byte  RETURNPATH_ERR_HARDWARE = 14;   

	/**
	* The STB doesn't contain a modem!
	*/
	final public static byte  RETURNPATH_ERR_MISSING_HARDWARE = 15;   

	/**
	* Failure in setting the PPP options for LCP or CHAP or others
	*/
	final public static byte  RETURNPATH_ERR_PPP_CONFIG = 16;   

	/**
	* If IP address used for PPP open is a broadcast IP
	*/
	final public static byte  RETURNPATH_ERR_INVALID_ADDRESS = 17;   

	/**
	* Connection established already
	*/
	final public static byte  RETURNPATH_ERR_ALREADY_CONNECTED = 18;   

	/**
	* Failed due to server error.
	*/
	final public static byte  RETURNPATH_ERR_FAILED_CHAP = 19;

	/**
	* Failed due to server authentication error.
	*/
	final public static byte  RETURNPATH_ERR_FAILED_PAP = 20;

	/**
	* Interface already closed
	*/
	final public static byte   RETURNPATH_ERR_ALREADY_DISCONNECTED = 21;

	/**
	* Error status when close call fails.
	*/
	final public static byte   RETURNPATH_ERR_DEVICE_CLOSE = 22;

/***********************************************************************************************************************************/	
	/**
	 * Called by the system when the network link has changed status.
	 *
	 * @param	interfaceUp		<code>true</code> if the interface has just become live,
	 *							<code>false</code> if the connection has been dropped.
	 * @param	lastErrorArea	The <b>area</b> code of the last fault found in the comms link.
	 *							Used to diagnose dial-up / connection difficulties.
	 *							This may be one of the RETURNPATH_ERR_*** values.	 
	 * @param	lastErrorFault	The <b>fault code</b> of the last fault found in the comms link.
	 *							Used to diagnose dial-up / connection difficulties.
	 *							This may be one of the RETURNPATH_FAULT_*** values.
	 */
	void returnPathStatusChanged( boolean interfaceUp, byte lastErrorArea, byte lastErrorFault );
}
