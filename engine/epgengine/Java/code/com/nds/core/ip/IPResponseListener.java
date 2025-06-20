/* ****************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L 
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  
 *  Task/Module Name    :  Proj.com.nds.epg.ip
 *  File Name           :  IPResponseListener.java 
 *  Author              :  Senapathyt
 *  Originated          :
 *  Description         : Interface responseListener
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/

package com.nds.core.ip;

/**
 * <br>
 * An object that implements this interface is used by the application to
 * receive the response notification from IPManager for the request sent.
 */

public interface IPResponseListener {

	/**
	 * Response status suggesting that server is not available
	 */
	public static final int RESPONSE_STATUS_SERVER_NOT_AVAILABLE = 0;

	/**
	 * Response status suggesting that bad request has been made
	 */
	public static final int RESPONSE_STATUS_BAD_REQUEST = 1;

	/**
	 * Response status suggesting that response received is OK
	 */
	public static final int RESPONSE_STATUS_REPONSE_OK = 2;

	/**
	 * Response status suggesting that response received is NOT OK
	 */
	public static final int RESPONSE_STATUS_REPONSE_NOT_OK = 3;

	/**
	 * Response status suggesting that receiver timeout
	 */
	public static final int RESPONSE_STATUS_RECV_TIMEDOUT = 4;

	/**
	 * Response status suggesting that socket error
	 */
	public static final int RESPONSE_STATUS_SOCKET_ERROR = 5;

	/**
	 * Response status suggesting that no buffer space available
	 */
	public static final int RESPONSE_STATUS_NO_BUFFER_SPACE = 6;

	/**
	 * Response status suggesting that network connection is lost
	 */
	public static final int RESPONSE_STATUS_NETWORK_CONNECTIVITY_LOST = 7;

	/**
	 * Response status suggesting that Secure Gateway Error has occured
	 */
	public static final int RESPONSE_STATUS_SGW_ERROR   =   8;                

	/**
	 * Response status suggesting that Secure Gateway Error due to card failure
	 */
	public static final int RESPONSE_STATUS_SGW_CARD_STATUS_FAIL    =   9;    

	public static final int RESPONSE_STATUS_SGW_CARD_IN_PROGRESS    =   10;     

	public static final int RESPONSE_STATUS_SGW_CARD_NOT_ENOUGH_BUFFER_SPACE    =   11; 

	public static final int RESPONSE_STATUS_SGW_CARD_AUTHENTICATION_FAILED  =   12; 

	public static final int RESPONSE_STATUS_SGW_CARD_COMMUNICATION_TIMEOUT  =   13; 

	public static final int RESPONSE_STATUS_SGW_CARD_DATA_INVALID   =   14;   

	public static final int RESPONSE_STATUS_SGW_CARD_NO_FREE_BUFFER =   15;   

	public static final int RESPONSE_STATUS_SGW_CARD_INVALID_ID =   16;    

	public static final int RESPONSE_STATUS_SGW_CARD_INVALID_CHALLENGE  =   17; 

	public static final int RESPONSE_STATUS_SGW_CARD_BUFFER_OVERFLOW    =   18;   

	public static final int RESPONSE_STATUS_SGW_CARD_SEND_OVERFLOW  =   19;   

	public static final int RESPONSE_STATUS_SGW_CARD_SEND_FAILURE   =   20;
    
	/**
	 * Response status suggesting that DNS is failed
	 */
	public static final int OIG_NAME_RESOLUTION_FAILED = 21;

	/**
	 * OIG internal error
	 */

	public static final int OIG_INTERNAL_ERROR = 22;

	/**
	 * Response status suggesting that the OIG buffer for the requested query
	 * is insufficient.
	 */
	public static final int OIG_INSUFFICIENT_MEMORY = 23;

	/**
	 * Method for response notification.
	 * 
	 * @param status
	 *            As mentioned in {@link com.nds.core.ip.IPResponseListener}
	 * @param response
	 *            IPResponse object {@link com.nds.core.ip.IPResponse}
	 * 
	 */
	public void notifyResponse(int status, IPResponse response);
}

