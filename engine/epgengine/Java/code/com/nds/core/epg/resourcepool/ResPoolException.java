/********************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             	*
*                                                                             	*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       	*
* without whose prior written permission its contents must not be published,  	*
* adapted or reproduced in any form or disclosed or issued to any third party.	*
*********************************************************************************
*                                                                             	*
*  Project Name         :  ResourcePool                                       	*
*  Task/Module Name     :  com.nds.core.epg.resourcepool                       	*
*  File Name            :  ResPoolException.java		                 		*
*  Author               :  Sujay B                                        		*
*  Originated           :                                                 		*
*                                                                             	*
*  Description          :  								                 		*
*																			  	*
*********************************************************************************/

package com.nds.core.epg.resourcepool;

import com.nds.buildconfig.BuildConfig;

public class ResPoolException extends Exception {

	/**
	 * Indicates the Passed parameter is invalid
	 */
	public static final int INVALID_PARAMETER = 0;
	
	/**
	 * Indicates the Resource is not available in the ResourcePool
	 */
	public static final int RESOURCE_NOT_FOUND = 1;

	/**
	 * Indicates the Passed SchemaID is Invalid
	 */
	public static final int INVALID_SCHEMA_ID = 2;


	/**
     * Identifier indicating the message-id of the exception.
     */
    private int msgID;

	/**
	     * Constructs the ResPoolException object with message-id as an argument
	     *
	     * @param msgID
	     *      the message id for the constructor
	*/     
    public ResPoolException(final int msgID) {
        super(getMessage(msgID));
        this.msgID = msgID;
    }

    /**
     * Constructs the ResPoolException object with message-string as an argument
     *
     * @param msg
     *      String corresponding to the message-id
     */
    public ResPoolException(final String msg) {
        super(msg);
    }

	/**
	 * Gets the message ID of the exception
	 * 
	 * @return message ID of the exception occurred
	 */
    public int getMessageId() {
        return msgID;
    }
     
	/**
	 * Gets the reason for the message in String
	 * 
	 * @return the <code>String</code> corresponding the message id is
	 *         returned
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage(){
		return (getMessage(msgID));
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
			case INVALID_PARAMETER:
				message = "Invalid Parameter";
				break;
					
			case RESOURCE_NOT_FOUND:
				message = "Resource Not Found";
				break;
				
			case INVALID_SCHEMA_ID:
				message = "Invalid Schema ID";
				break;
				
			default:
				message = "Unkown Reason";
				break;
			}
		}
		
		return message;
	}
		
}
