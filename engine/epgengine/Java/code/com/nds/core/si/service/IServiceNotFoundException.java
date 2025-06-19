//[FEATURE_IXTV_START]//
/* ******************************************************************************
 *           Copyright (c) 2014       : CISCO 						           	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.si.service								*
 *  File Name           :  IServiceNotFoundException.java            		    *
 *  Author              :  Sunil H                                     			*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.si.service;

/**
 * <code>IServiceNotFoundException</code> represents the Exception for the
 * service which are not able to locate in the list.
 * <p>
 * It will be thrown on different si operation.
 * </p>
 */
public class IServiceNotFoundException extends Exception {
	/**
	 * Indicates that error in linkage services query.
	 */
	public static final int UNABLE_TO_FIND_SERVICE = 3;
	/**
	 * Message Id of the Exception.
	 */
	private long msgID;

	/**
	 * Constructor which takes a message id as the input.
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 */
	public IServiceNotFoundException(final long msgID) {
		this.msgID = msgID;
	}

	/**
	 * Constructor which takes a message id and string as the input.
	 * 
	 * @param msgID
	 *            Message Id of the Exception.
	 * @param msg
	 *            Message String
	 */
	public IServiceNotFoundException(final long msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Method is used to get the message id.
	 * 
	 * @return the message id.
	 */
	public long getMessageId() {
		return msgID;
	}
}
//[FEATURE_IXTV_END]//