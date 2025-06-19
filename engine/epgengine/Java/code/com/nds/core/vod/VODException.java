
package com.nds.core.vod;

import com.nds.buildconfig.BuildConfig;

/**
 * This exception is raised by VOD classes to indicate various error conditions
 */
public class VODException extends Exception
{
    /** An exception code to signal that no Ethernet connection is available for VOD over IP */
    public static final int VOD_ERROR_NO_ETHERNET_CONN      = 1;

    /** An exception code to signal that no IP network connection is available for VOD over IP */
    public static final int VOD_ERROR_NO_IP_NETWORK_CONN    = 2;

    /** An exception code to signal that no OIG connection is available for VOD over IP */
    public static final int VOD_ERROR_NO_OIG_CONN           = 3;

    /** An exception code to signal that an unknown error has occured */
    public static final int VOD_ERROR_UNKNOWN               = 4;

    /** An exception code to signal that no SRM connection is available for VOD over IP */
    public static final int VOD_ERROR_NO_SRM_CONN           = 5;

    /** An exception code to signal that no video server connection is available for VOD over IP */
    public static final int VOD_ERROR_NO_SERVER_CONN        = 6;

    /** An exception code to signal that the requested operation is not supported by this VOD implementation */
    public static final int VOD_ERROR_FEATURE_NOT_SUPPORTED = 7;

    /** An exception code to signal that the STB has already been tuned to the IP stream associated with the session */
    public static final int VOD_ERROR_ALREADY_TUNED         = 8;

    /**
     * An exception code to signal that the STB is not having the VOD Diagnostics information, as the VOD session
     * are not availible
     */
    public static final int VOD_DIAGNOSTICS_NOT_AVAILIBLE         = 9;

    /**
     * An exception code to signal that fail to set VOD SNMP information with lower layers.
     */
    public static final int VOD_SNMP_SET_FAILED         = 10;

   /**
     * An exception code to signal that ip carrier are not present.
     */
     public static final int VOD_IP_CARRIER_NOT_PRESENT = 34 ;
     
     /**
      * An exception code to signal that TSTV Info is disabled.
      */
     public static final int VOD_TSTV_INFO_DISABLED = 35 ;

    /**
    * VOD GROUP ID ACQUISATION STATUS
    */
    /** An exception code to signal that the group id has not acquired Yet */
    public static final int STATUS_GROUP_ID_NOT_ACQUIRED_YET = 0xFFEE;

    /** An exception code to signal that the group id has not acquired bcz of network conectivity lost */
    public static final int STATUS_NETWORK_CONNECTIVITY_LOST = 0xFFEF;
    /** An exception code to signal that the group id acquistion is asynchronous */
    public static final int STATUS_ASYNCHRONOUS = 0xFFF0;
    /** An exception code to signal that the group id acquisation is in progress */
    public static final int STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS = 0xFFED;
    /** An exception code to signal that error in group id acquisation **/
    public static final int STATUS_GROUP_ID_ACQ_ERROR = 0xFFFF;


    ///////////////////////////////
    //// private members    ///////
    ///////////////////////////////
    /**
     * The actual code associated with this exception.
     */
    private int errorCode;


    /**
     * Default constructor. The error code would be set to VOD_ERROR_UNKNOWN
     *
     */
    public VODException()
    {
        super();
        errorCode = VOD_ERROR_UNKNOWN;
    }


    /**
     * Constructor.
     * @param code - the error code. Must be one of constants specified in this class.
     */
    public VODException(final int code )
    {
        errorCode = code;
    }


    /**
     * Constructor.
     * @param code - the error code. Must be one of constants specified in this class.
     * @param code - the exception msg.
     */
    public VODException(final int code, final String msg )
    {
        super(msg);
        errorCode = code;
    }


    /**
     * Constructor. The error code would be set to VOD_ERROR_UNKNOWN
     * @param code - the exception msg.
     */
    public VODException(final String msg )
    {
        super(msg);
        errorCode = VOD_ERROR_UNKNOWN;
    }


    /**
     * Gets the error code conveyed in this exception object.
     * @return int code - the error code.
     */
    public int getCode()
    {
        return errorCode;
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

		String ErrMsg = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {

			case VOD_ERROR_NO_ETHERNET_CONN:
				ErrMsg = "VOD_ERROR_NO_ETHERNET_CONN";
				break;

			case VOD_ERROR_NO_IP_NETWORK_CONN:
				ErrMsg = "VOD_ERROR_NO_IP_NETWORK_CONN";
				break;

			case VOD_ERROR_NO_OIG_CONN:
				ErrMsg = "VOD_ERROR_NO_OIG_CONN";
				break;

			case VOD_ERROR_UNKNOWN:
				ErrMsg = "VOD_ERROR_UNKNOWN";
				break;

			case VOD_ERROR_NO_SRM_CONN:
				ErrMsg = "VOD_ERROR_NO_SRM_CONN";
				break;
			case VOD_ERROR_NO_SERVER_CONN:
				ErrMsg = "VOD_ERROR_NO_SERVER_CONN";
				break;
			case VOD_ERROR_FEATURE_NOT_SUPPORTED:
				ErrMsg = "VOD_ERROR_FEATURE_NOT_SUPPORTED";
				break;
			case VOD_ERROR_ALREADY_TUNED:
				ErrMsg = "VOD_ERROR_ALREADY_TUNED";
				break;
			case VOD_DIAGNOSTICS_NOT_AVAILIBLE:
				ErrMsg = "VOD_DIAGNOSTICS_NOT_AVAILIBLE";
				break;
			case VOD_SNMP_SET_FAILED:
				ErrMsg = "VOD_SNMP_SET_FAILED";
				break;
			case VOD_IP_CARRIER_NOT_PRESENT:
				ErrMsg = "VOD_IP_CARRIER_NOT_PRESENT";
				break;
			case VOD_TSTV_INFO_DISABLED :
				ErrMsg = "VOD_INVALID_TSTV_SERVICE";
				break;
			case STATUS_GROUP_ID_NOT_ACQUIRED_YET:
				ErrMsg = "STATUS_GROUP_ID_NOT_ACQUIRED_YET";
				break;
			case STATUS_NETWORK_CONNECTIVITY_LOST:
				ErrMsg = "STATUS_NETWORK_CONNECTIVITY_LOST";
				break;
			case STATUS_ASYNCHRONOUS:
				ErrMsg = "STATUS_ASYNCHRONOUS";
				break;
			case STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS:
				ErrMsg = " STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS";
				break;	
			default:
				ErrMsg = "Incorrect Exception ID";
				break;
			}
		}

		return ErrMsg;
	}
}
