//[FEATURE_IP_SUPPORT_START]//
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
 *  Task/Module Name    :  com.nds.epg.ip
 *  File Name           :  IPData.java 
 *  Author              :  Senapathyt
 *  Originated          :
 *  Description         : Interface to set/get server request/response
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Modification History)
 *  -------------------------------------------------------
 *  
 ******************************************************************************/
package com.nds.core.ip;


 class IPResponseImpl implements IPResponse {

	private byte[] responseBuffer;

	private int requestTag;

    private static final int JNI_OK = 0;

	protected IPResponseImpl(int requestTag) throws IPException {

		this.requestTag = requestTag;
		if(JNI_OK != natGetOIGResponseData(this))
		{
            throw new IPException(IPException.OIG_RESPONSE_NOT_AVAILABLE);
		}
	}

	/**
	 * Get the response string.
	 * 
	 * @return response string
	 */
	public String getResponseString() {
		return new String(responseBuffer);
	}

	/**
	 * The response is returned here as a byte array.
	 * 
	 * @return response string
	 */
	public byte[] getResponse() {
		return this.responseBuffer;
	}

	/**
	 * Get the request id for the request corresponding to this response.
	 * 
	 * @return request ID
	 */
	public int getRequestID() {
		return this.requestTag;
	}

	/* Native Method */

	 private static native int natGetOIGResponseData(
			IPResponseImpl response);

}
//[FEATURE_IP_SUPPORT_END]//
