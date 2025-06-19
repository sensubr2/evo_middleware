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
 *  Task/Module Name    :  com.nds.core.ip
 *  File Name           :  IPResponse.java 
 *  Author              :  Senapathyt
 *  Originated          :
 *  Description         : Interface for IPResponse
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
 * The IPResponse representing the response for the IPRequest sent.
 */
public interface IPResponse {

	/**
	 * Get the response string.
	 * 
	 * @return response string
	 */
	public String getResponseString();

	/**
	 * The response is returned here as a byte array.
	 * 
	 * @return response string as byte array
	 */
	public byte[] getResponse();

	/**
	 * Get the request id for the request corresponding to this response.
	 * 
	 * @return request ID
	 */
	public int getRequestID();
}

