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
 *  Task/Module Name    :  com.nds.epg.system.TransportStream					*
 *  File Name           :  TransportStreamException.java                      	*
 *  Author              :  Raghu G  	                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various TransportStream module*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.3  $$Author:   satisha  $$Date:   Apr 27 2007 18:26:26  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.transportstream;

import com.nds.buildconfig.BuildConfig;

/**
 * TransportStreamException
 */
public class TransportStreamException extends Exception {

	/**
	 * Invalid Transport STream
	 */
	public static final int INVALID_TRANSPORT_STREAM_TYPE = 0;

	/**
	 * Signal quality monitoring failure
	 */
	public static final int SIGNAL_QUALITY_MONITORING_FAILED = 1;

	/**
	 * Signal quality monitoring failure
	 */
	public static final int TUNER_STATUS_NOT_AVAILABLE = 2;

	/**
	 * Signal quality extended event monitoring failure
	 */
	public static final int SIGNAL_QUALITY_EX_MONITORING_FAILED = 3;

	/**
	 * No delivery descriptor for the region
	 */
	public static final int NO_DELIVERY_DESC_FOR_REGION = 0xFFF5;

	/**
	 * Unable to set the supplementary network information
	 */
	public static final int UABLE_TO_ADD_SUPPLEMENTARY_NETWORK_INFORMATION = 0x4;

	
	/**
	 * Signal quality monitoring failure
	 */
	public static final int SIGNAL_INFORMATION_MONITORING_FAILED = 5;

	/**
	 * Unable to start network scan based on the network type.
	 * Using the NIT table for scanning
	 */
	public static final int UNABLE_START_NW_SCAN_ON_NIT_DELIVERY = 6;

	/**
	 * Unable to get the home TS service referance.
	 */
	public static final int HOME_TS_SERVICE_REF_NOT_FOUND = 7;

	/**
	 * Satellite Diseqc port mapping failed
	 */
	public static final int NETWORK_PORT_MAPPING_FAILED = 8;


	private int msgID;

	/**
	 * Constructs a new exception with <code>null</code> as its detail
	 * message. The cause is not initialized, and may subsequently be
	 * initialized by a call to {@link #initCause}.
	 *
	 * @param msgID
	 */
	public TransportStreamException(final int msgID) {
		super(getMessage(msgID));
		this.msgID = msgID;
	}

	/**
	 * Constructs a new exception with <code>null</code> as its detail
	 * message. The cause is not initialized, and may subsequently be
	 * initialized by a call to {@link #initCause}.
	 *
	 * @param msgID
	 *
	 * @param Message
	 */
	public TransportStreamException(final int msgID, final String msg) {
		super(msg);
		this.msgID = msgID;
	}

	/**
	 * Gets the message ID of the exception
	 *
	 * @return message ID
	 */
	public int getMessageId() {
		return msgID;
	}

	/**
	 * Gets the reason for the message in String
	 *
	 * @see java.lang.Throwable#getMessage()
	 */
	public String getMessage() {
		return (getMessage(msgID));
	}

	/**
	 * Gets the reason for the message in String
	 *
	 * @param exceptionID
	 *            exception identifier
	 *
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {

		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case INVALID_TRANSPORT_STREAM_TYPE:
				message = "Invalid Stream Type";
				break;

			case SIGNAL_QUALITY_MONITORING_FAILED:
				message = "Signal quality monitoring failed";
				break;

			case SIGNAL_QUALITY_EX_MONITORING_FAILED:
				message = "Signal quality extended event monitoring failed";
				break;

			case TUNER_STATUS_NOT_AVAILABLE:
				message = "tuner status not available";
				break;

			case NO_DELIVERY_DESC_FOR_REGION:
				message = "No delivery descriptor for this region";
				break;
				
			case UABLE_TO_ADD_SUPPLEMENTARY_NETWORK_INFORMATION:
				message = "Unable to set the supplementary network information";
				break;

			case SIGNAL_INFORMATION_MONITORING_FAILED:
				message = "Signal information monitoring failed";
				break;		

			case UNABLE_START_NW_SCAN_ON_NIT_DELIVERY:
			    message = "Unable to start network scan based on the network type";
			    break;

			case HOME_TS_SERVICE_REF_NOT_FOUND:
				message = "Unable to get HomeTS service locator";
				break;

			case NETWORK_PORT_MAPPING_FAILED:
				message = "Satellite Diseqc Port Mapping Failed.";
				break;

			default:
				message = "Unkown reason";
				break;
			}
		}
		
		return message;
	}

}

