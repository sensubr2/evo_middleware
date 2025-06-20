/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name		:  VMEngine                         					*
 *  Task/Module Name	:  com.nds.core.oig										*
 *  File Name           :  Response.java   	                  	       			*
 *  Author              :  SHIV K /Abhishek V       		                    *
 *  Originated         	:									                  	*
 *                                                                             	*
 *  Description         :  This is a supporting class for the propagating the	*
 *  					   OIG response to the Requestor.In order to preserve 	*
 *  					   the data the setter methods have been removed and 	*
 *  					   class is final as well as the class members.			*										*
 *                                                                             	*
 ********************************************************************************/
//[FEATURE_IP_OIG_CLIENT_START]//
package com.nds.core.oig;

/**
 * <P>
 * This is a supporting class for the propagating the VOD response to the
 * <code>Requestor</code> In order to preserve the data the setter methods
 * have been removed and class is final as well as the class members.
 * </P>
 * 
 */
public abstract interface Response {

	/**
	 * Constructor
	 * 
	 * @param responseBytes
	 *            the response array obtained from OIG.
	 * @param responseType
	 *            OIG response type.
	 */
	/*
	 * Response(byte[] responseBytes, int type) { this.responseBytes =
	 * responseBytes; this.requestType = type; }
	 */
	// TODO Need to block public interface
	/**
	 * Gets response bytes that are obtained from OIG.
	 * 
	 * @return an byte array that has the response bytes.
	 */
	/*
	 * protected byte[] getBytes() { return responseBytes; }
	 */

	/**
	 * Gets the response type.
	 * 
	 * @return
	 */
	public int getType();
}
//[FEATURE_IP_OIG_CLIENT_END]//
