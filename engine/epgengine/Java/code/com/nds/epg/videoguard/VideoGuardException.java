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
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  VideoGuardException.java 		     				*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.7  $$Author:   pramodk  $$Date:   Jun 13 2007 21:07:50  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is thrown, whenever the VideoGuard related operations to be
 * performed are unsuccessful. These could be invalid purchase options, purchase
 * fail, invalid CA status etc.
 */
public class VideoGuardException extends Exception {

	/**
	 * No purchase options available
	 */
	public static final int PURCHASE_OPTION_UNAVAILABLE = 1;

	/**
	 * CA account information not available
	 */
	public static final int CA_ACCOUNT_INFO_UNAVAILABLE = 2;

	/**
	 * Purchasing failed
	 */
	public static final int PURCHASING_FAILED = 3;

	/**
	 * Invalid Purchase option
	 */
	public static final int INVALID_PURCHASE_OPTION = 4;

	/**
	 * Invalid CA Status.
	 */
	public static final int INVALID_CA_STATUS = 5;

	/**
	 * Invalid CA Problem
	 */
	public static final int INVALID_CA_PROBLEM = 6;

	/**
	 * Purchase Information not available.
	 */
	public static final int EVENT_ENQUIRY_FAILED = 7;

	/**
	 * Canceling a purchase failed.
	 */
	public static final int CANCEL_PURCHASE_FAILED = 8;

	/**
	 * Creation of purchase list failed.
	 */
	public static final int UNABLE_TO_CREATE_PURCHASE_LIST = 9;

	/**
	 * overriding restrictions failed.
	 */
	public static final int OVERRIDE_RESTRICTIONS_FAILED = 10;

	/**
	 * Failed to get the OPPV identifier for the PPV event.
	 */
	public static final int OPPV_IDENTIFIER_QUERY_FAILED = 11;

	/**
	 * Failed to set Bouquet ID in NVRAM
	 */
	public static final int SET_BOUQUET_OPERATION_FAILED = 12;

	/**
	 * No Bouquet Entry in Persistent Memory.
	 */
	public static final int BOUQUET_ID_NOT_PRESENT = 13;

	/**
	 * Unable to retrieve Region data from Smart card.
	 */
	public static final int UNABLE_TO_RETRIVE_REGION_DATA = 14;

	/**
	 * Unable to retrieve currency information from smart card
	 */
	public static final int UNABLE_TO_RETRIVE_CURRENCY_ID = 15;

	/**
	 * Unable to retrieve price string from smart card
	 */
	public static final int UNABLE_TO_RETRIVE_PRICE_STRING = 16;

	/**
	 * Unable to Set Country and Region
	 */
	public static final int UNABLE_TO_SET_COUNTRY_AND_REGION = 17;

	/**
	 * Purchase info update failed
	 */
	public static final int PURCHASE_INFO_UPDATE_FAILED = 18;

	/**
	 * CA image version information not available
	 */
	public static final int CA_IMAGE_VERSION_INFO_UNAVAILABLE = 19;

	/**
	 * Unknown CA system ID's are not available.
	 */
	public static final int CA_UNKNOWN_CA_SYSTEM_ID_UNAVAILABLE = 20;

	/**
	 *invalid component passed for inquiry
	 */
	public static final int INVALID_COMPONENT_TYPE = 21;

	/**
	 * Card is not inserted.
	 */
	public static final int CARD_NOT_INSERTED = 22;

	/**
	 * Failed to retrive country code from SC.
	 */
	public static final int UNABLE_TO_RETRIVE_COUNTRY_CODE = 23;

	/**
	 * Failed to retrive Region ID from SC.
	 */
	public static final int UNABLE_TO_RETRIVE_REGION_ID = 24;

	/**
	 * CA callback module is busy.
	 */
	public static final int CA_CALLBACK_MODULE_BUSY = 25;

	/**
	 * CA callback is not enabled.
	 */
	public static final int CA_CALLBACK_NOT_ENABLED = 26;

	/**
	 * Initiate CA callback is failed.
	 */
	public static final int CA_CALLBACK_FAILED = 27;

	/**
	 * Failed to retrieve CA Subscription data.
	 */
	public static final int UNABLE_TO_RETRIEVE_CA_SUBSCRIPTION_DATA = 28;

      /**
        * Canceling the request of purchase option failed.
        */
	public static final int CANCEL_EVENT_ENQUIRY_FAILED = 29;

	/**
        * Request of authorization check  failed.
        */
	public static final int AUTHORIZATION_CHECK_FAILED = 30;

	/**
	 * Request for cancel authorization failed.
	 */
	public static final int REQUEST_TAG_NOT_EXIST = 31;

	/**
	 * Request for DRMA status failed.
	 */
	public static final int DRMA_STATUS_QUERY_FAILED = 32;

	/**
	 * Getting Domain Id is failed.
	 */
	public static final int GET_DOMAIN_ID_FAILED = 33;

	/**
	 * Unable to retrieve Region data from Smart card.
	 */
	public static final int UNABLE_TO_RETRIVE_EXT_DIAG_DATA = 34;

	/**
	 * Unable to retrieve Service Bitmap data from Smart card.
	 */
	public static final int UNABLE_TO_RETRIVE_SERVICE_BITMAP_DATA = 35;

	/**
	 * Unable to retrieve PPV Series data from Smart card.
	 */
	public static final int UNABLE_TO_RETRIVE_PPV_SERIES_DATA = 36;

	/**
	 * Unable to retrieve OPPV table data from Smart card.
	 */
	public static final int UNABLE_TO_RETRIVE_OPPV_TABLE_DATA = 37;

        /**
         * Failed to set White List FTA service
         */
	public static final int UNABLE_TO_SET_WHITELISTFTASERVICE = 38;

	/**
	 * Exception ID
	 */
	private int exceptionID;

	/**
	 * Constructs a VideoGuard Exception object
	 */
	public VideoGuardException() {
		super();
	}

	/**
	 * Constructs a VideoGuard Exception object, with the given identifier and
	 * message
	 * 
	 * @param exceptionId
	 * @param message
	 */
	public VideoGuardException(final int exceptionId, final String message) {
		super(message);
		this.exceptionID = exceptionId;
	}

	/**
	 * Constructs a VideoGuard Exception object, with the given identifier
	 * 
	 * @param exceptionId
	 */
	public VideoGuardException(final int exceptionId) {
		super(getMessage(exceptionId));
		this.exceptionID = exceptionId;
	}

	/**
	 * Gets the Exception Id of the exception that was thrown
	 * 
	 * @return int identifier
	 */
	public int getExceptionId() {
		return this.exceptionID;
	}

	/**
	 * Gets the error message of the id specified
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

			case PURCHASE_OPTION_UNAVAILABLE:
				message = "Purchase Option unavailable";
				break;

			case CA_ACCOUNT_INFO_UNAVAILABLE:
				message = "CA Account info unavailable";
				break;

			case PURCHASING_FAILED:
				message = "Purchasing failed";
				break;

			case INVALID_PURCHASE_OPTION:
				message = "Invalid purchase option";
				break;

			case INVALID_CA_STATUS:
				message = "Invalid CA Status";
				break;

			case INVALID_CA_PROBLEM:
				message = "Invalid CA Problem";
				break;

			case EVENT_ENQUIRY_FAILED:
				message = "Event Enquiry failed";
				break;

			case CANCEL_PURCHASE_FAILED:
				message = "Cancel of Purchase failed";
				break;

			case UNABLE_TO_CREATE_PURCHASE_LIST:
				message = "Creating purchase list failed";
				break;

			case OVERRIDE_RESTRICTIONS_FAILED:
				message = "Override restrictions failed";
				break;

			case OPPV_IDENTIFIER_QUERY_FAILED:
				message = "Failed to get the OPPV identifier for the PPV event";
				break;

			case SET_BOUQUET_OPERATION_FAILED:
				message = "Failed to set Bouquet ID in NVRAM ";
				break;

			case BOUQUET_ID_NOT_PRESENT:
				message = "No Bouquet Entry in Persistent Memory";
				break;

			case UNABLE_TO_RETRIVE_REGION_DATA:
				message = "Failed to Retreive Region information from Smart Card";
				break;

			case UNABLE_TO_RETRIVE_PRICE_STRING:
				message = "Failed to Retreive Currency String from Smart Card";
				break;

			case UNABLE_TO_SET_COUNTRY_AND_REGION:
				message = "Failed to Set Country and Region";
				break;

			case PURCHASE_INFO_UPDATE_FAILED:
				message = "Purchase info update failed";
				break;

			case CA_IMAGE_VERSION_INFO_UNAVAILABLE:
				message = "Image version information is not available";
				break;
			case CA_UNKNOWN_CA_SYSTEM_ID_UNAVAILABLE:
				message = "UnKnown CA System ID's are not available";
				break;

			case INVALID_COMPONENT_TYPE:
				message = "Invalid component type passed for enquiry";
				break;

			case CARD_NOT_INSERTED:
				message = "Card is not inserted in the box";
				break;

			case UNABLE_TO_RETRIVE_COUNTRY_CODE:
				message = "Failed to retrive country code from SC";
				break;

			case UNABLE_TO_RETRIVE_REGION_ID:
				message = "Failed to retrive Region ID from SC";
				break;

			case CA_CALLBACK_MODULE_BUSY:
				message = "CA callback module is busy";
				break;

			case CA_CALLBACK_NOT_ENABLED:
				message = "CA callback is not enabled";
				break;

			case CA_CALLBACK_FAILED:
				message = "Initiate CA callback is failed";
				break;

			case UNABLE_TO_RETRIEVE_CA_SUBSCRIPTION_DATA:
			    message = "Failed to retrieve CA Subscription data.";
			    break;

			case CANCEL_EVENT_ENQUIRY_FAILED:
			    message = "Canceling the request of purchase option failed.";
			    break;
                
			case AUTHORIZATION_CHECK_FAILED:
			    message = "Request of authorization check  failed.";
			    break;
				
			case REQUEST_TAG_NOT_EXIST:
				message = "Request for cancel authorization failed.";
				break;

			case DRMA_STATUS_QUERY_FAILED:
				message = "Request for DRMA status failed.";
				break;

			case GET_DOMAIN_ID_FAILED:
				message = "Getting DRM Domain Id failed.";
				break;

			case UNABLE_TO_RETRIVE_EXT_DIAG_DATA:
				message = "Failed to Retreive Ext diagnostic information from Smart Card";
				break;

			case UNABLE_TO_RETRIVE_SERVICE_BITMAP_DATA:
				message = "Failed to Retreive Service Bitmap information from Smart Card";
				break;

			case UNABLE_TO_RETRIVE_PPV_SERIES_DATA:
				message = "Failed to Retreive PPV Series information from Smart Card";
				break;

			case UNABLE_TO_RETRIVE_OPPV_TABLE_DATA:
				message = "Failed to Retreive OPPV information from Smart Card";
				break;

			case UNABLE_TO_SET_WHITELISTFTASERVICE:
				message = "Unable to set white listed services.";
			    break;

			default:
				message = "Unrecognised exception";
				break;
			}
		}

		return message;
	}
}

