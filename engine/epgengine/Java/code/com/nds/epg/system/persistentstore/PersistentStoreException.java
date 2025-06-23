/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DTV
 *  Task/Module Name    :  com.nds.epg.system.setup
 *  File Name           :  PersistentStoreException.java
 *  Author              :  Raghug
 *  Originated          :
 *  Description         :
 *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.system.persistentstore;

import com.nds.buildconfig.BuildConfig;

/**
 * Thrown when a read or write operation on the Persistent Store (NVRAM) is
 * failed. Gives no further information.
 */
public class PersistentStoreException extends Exception {


	/**
	 * Exception ID -Unable to retrieve from NVRAM
	 */
	public static final int NVRAM_GET_FAILED = 1;

	/**
	 * Exception ID -Unable to write to NVRAM
	 */
	public static final int NVRAM_SET_FAILED = 2;

	/**
	 * Exception ID -Invalid Data retrieved
	 */
	public static final int NVRAM_INVALID_DATA = 3;

    /**
     * Exception ID - Operation Failed
     */
	public static final int OPERATION_FAILED = 4;

    /**
     * Exception ID - Undefined exception
     */
    public static final int NVRAM_UNDEFINED = 5;

    /**
     * Exception ID - IP Interface is not Open
     */
    public static final int IP_OPERATION_FAILED_INTERFACE_NOT_OPEN = 6;

    /**
     * Exception ID - Feature not supported for the IP Interface
     */
    public static final int IP_OPERATION_FAILED_FEATURE_NOT_SUPPORTED_FOR_INTERFACE = 7;

    /**
     * Exception ID - No Network Parameters for maual IP settings
     */
    public static final int IP_OPERATION_FAILED_NO_NETWORK_PARAMETERS = 8;

   /**
     * Exception ID - Invalid IP Address for maual IP settings
     */
    public static final int IP_OPERATION_FAILED_INVALID_IP_ADDRESS = 9;
   /**
     * Exception ID - Invalid Subnetmask  address for maual IP settings
     */
    public static final int IP_OPERATION_FAILED_INVALID_SUBNET_MASK = 10;
   /**
     * Exception ID - Invalid gateway adress for maual IP settings
     */
    public static final int IP_OPERATION_FAILED_INVALID_GATEWAY = 11;

    /** Exception ID - Invalid auto standby mode. */
    public static final int AUTOSTANDBY_INVALID_MODE = 12;

    /** Exception ID - Invalid auto standby operating period start time.*/
    public static final int AUTOSTANDBY_INVALID_OPERATING_PERIOD_START_TIME = 13;

    /** Exception ID - Invalid auto standby operating period end time. */
    public static final int AUTOSTANDBY_INVALID_OPERATING_PERIOD_END_TIME = 14;

    /** Exception ID - Invalid auto standby warning period*/
    public static final int AUTOSTANDBY_INVALID_WARNING_PERIOD = 15;

    /** Exception ID - Invalid auto standby inactive period. */
    public static final int AUTOSTANDBY_INVALID_INACTIVE_PERIOD =  16;

    /** Exception ID - Auto standby operating period start and end time are same. */
    public static final int AUTOSTANDBY_EQUAL_START_END_TIME = 17;

    /** Exception ID - Auto standby inactivity period is greater then standby operating period. */
    public static final int AUTOSTANDBY_OPERATING_PERIOD_INACTIVITY_PERIOD_CONFLICT = 18;

    /** Exception ID - Auto standby warning period is greater then standby inactivity period. */
    public static final int AUTOSTANDBY_INACTIVITY_PERIOD_WARNING_PERIOD_CONFLICT = 19;

    /** Exception ID - The active entry point is not from the list of entry points stored in NVRAM */
    public static final int ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_NVRAM = 20;

    /** Exception ID - The active entry point is not from the list of entry points listed in client.h */
    public static final int ACTIVE_ENTRY_POINT_NOT_AVAILABLE_IN_CLIENT = 21;

	/**
	 * Exception ID - if number of active tuners exceeds active tuners available
	 * for that frontend type
	 */
	public static final int EXCEEDS_ACTIVE_TUNER_AVAILABILITY = 22;

	/**
	 * Exception ID - if simultaneous recordings exceeds maximum simultaneous
	 * recordings support for that frontend type
	 */
	public static final int EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT = 23;

	/**
	 * Exception ID - Unable to set or get Frontend configuration from
	 * Middleware
	 */
	public static final int FRONTEND_CONFIGURATION_FAILED = 24;

	/**
	 * Exception ID - Unable to get the country code from NVRAM
	 */
	public static final int COUNTRY_CODE_RETRIEVAL_FAILED = 25;

	private int exceptionID;

	/**
	 * Empty constructor
	 */
	public PersistentStoreException() {
		exceptionID = 0;
	}

	/**
	 * Constructs a PersistentStoreException with the given ID and message
	 *
	 * @param exceptionID
	 */
	public PersistentStoreException(final int exceptionID) {
		super(getMessage(exceptionID));
		this.exceptionID = exceptionID;
	}

	/**
	 * Constructs a PersistentStoreException with the given ID and message
	 *
	 * @param exceptionID
	 * @param msg
	 */
	public PersistentStoreException(final int exceptionID, final String msg) {
		super(msg);
		this.exceptionID = exceptionID;
	}

	/**
	 * Gets the exception ID
	 *
	 * @return
	 */
	public int getExceptionID() {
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
			case NVRAM_GET_FAILED:
				message = "NVRAM Get Failed";
				break;
			case NVRAM_SET_FAILED:
				message = "NVRAM Set Failed";
				break;
			case NVRAM_INVALID_DATA:
				message = "Invalid Data for NVRAM";
				break;
			case OPERATION_FAILED:
				message = "NVRAM Operation Failed";
				break;
			case NVRAM_UNDEFINED:
				message = "NVRAM Operation Undefined";
				break;
			case IP_OPERATION_FAILED_INTERFACE_NOT_OPEN:
				message = "IP Interface Not Open";
				break;
			case IP_OPERATION_FAILED_FEATURE_NOT_SUPPORTED_FOR_INTERFACE:
				message = "Feature Not Supported for IP Interface";
				break;
			case IP_OPERATION_FAILED_NO_NETWORK_PARAMETERS:
				message = "No Manual Parameters available to configure static IP";
				break;
			case IP_OPERATION_FAILED_INVALID_IP_ADDRESS:
				message = "IP operation failed because of invalid IP address";
				break;
			case IP_OPERATION_FAILED_INVALID_SUBNET_MASK:
				message = "IP operation failed because of invalid Subnetmask address";
				break;
			case IP_OPERATION_FAILED_INVALID_GATEWAY:
				message = "IP operation failed because of invalid Gateway address";
				break;
			case AUTOSTANDBY_INVALID_MODE:
				message = "Invalid Auto standby operating mode";
				break;
			case AUTOSTANDBY_INVALID_OPERATING_PERIOD_START_TIME:
				message = "Invalid auto standby operating period start time";
				break;
			case AUTOSTANDBY_INVALID_OPERATING_PERIOD_END_TIME:
				message = "Invalid auto standby operating period end time";
				break;
			case AUTOSTANDBY_INVALID_WARNING_PERIOD:
				message = "Invalid auto standby warning period";
				break;
			case AUTOSTANDBY_INVALID_INACTIVE_PERIOD:
				message = "Invalid auto standby inactive period";
				break;
			case AUTOSTANDBY_EQUAL_START_END_TIME:
				message = "Auto standby operating period start and end time are same";
				break;
			case AUTOSTANDBY_OPERATING_PERIOD_INACTIVITY_PERIOD_CONFLICT:
				message = "Auto standby inactivity period is greater then standby operating period";
				break;
			case AUTOSTANDBY_INACTIVITY_PERIOD_WARNING_PERIOD_CONFLICT:
				message = "Auto standby warning period is greater then standby inactivity period";
				break;
			case EXCEEDS_ACTIVE_TUNER_AVAILABILITY:
				message = " Number of active tuners exceeds active tuners available for that frontend type";
				break;
			case EXCEEDS_MAXIMUM_RECORDINGS_SUPPORT:
				message = "Simultaneous recordings exceeds maximum simultaneous recordings support for that frontend type";
				break;
			case FRONTEND_CONFIGURATION_FAILED:
				message = "Unable to set or get Frontend configuration from Middleware";

			default:
				break;
			}
		}

		return message;
	}

}
