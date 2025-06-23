/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  ServiceNotFoundException.java             			*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   ruchid  $$Date:   Apr 30 2007 12:28:16  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.si.service;

import com.nds.buildconfig.BuildConfig;

/**
 * <code>ServiceNotFoundException</code> represents the Exception for the
 * service which are not able to locate in the list.
 * <p>
 * It will be thrown on different si operation.
 * </p>
 */
public class ServiceNotFoundException extends Exception {

	/**
	 * Indicates that linkage service is not availabe
	 */
	public static final int LINKAGE_SERVICE_NOT_AVAILABE = 1;

	/**
	 * Indicates that error in linkage services query.
	 */
	public static final int UNABLE_TO_GET_LINKAGE_SERVICE = 2;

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
	public ServiceNotFoundException(final long msgID) {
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
	public ServiceNotFoundException(final long msgID, final String msg) {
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

	/**
	 * Gets the detailed description of the exception corresponding to the
	 * exception id
	 *
	 * @param exceptionID
	 *            is the exception identifier
	 *
	 * @return <code>String</code> message for the exception
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case LINKAGE_SERVICE_NOT_AVAILABE:
				message = "No linkage service available with passed linkage Type";
				break;
			case UNABLE_TO_GET_LINKAGE_SERVICE:
				message = "Unable to get the Linkage services";
				break;
            case UNABLE_TO_FIND_SERVICE:
    			message = "Unable to a find service";
    			break;
			default:
				message = "Unkown reason";
				break;
			}
		}

		return message;
	}
}