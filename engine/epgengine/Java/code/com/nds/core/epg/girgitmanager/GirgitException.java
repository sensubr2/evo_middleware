/********************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  GirgitManager                                       	*
 *  Task/Module Name    :  com.nds.core.epg.girgitmanager						*
 *  File Name           :  GirgitException.java				  					*
 *  Author              :  Venkata G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     	$$Author:     	$$Date:    								$ 	*
 *                                                                             	*
 ********************************************************************************/

package com.nds.core.epg.girgitmanager;


/**
 * GirgitException is thrown, whenever the girgit related operations to be
 * performed are unsuccessful.
 */

public class GirgitException extends Exception {

    /**
	 * Exception ID
	 */
    private int exceptionID;

    /**
	 * If application try to get resource pool before the resource pool initialization or ready,
	 * this exception is thrown.Once ResourcePool is ready, application will receive notification
	 * via GirgitResoucrPoolStatusListener
	 *
	 */
    public static final int RESOURCEPOOL_BUSY = 0;

    /**
	 * if the operation requested is not supported
	 */
    public static final int OPERATION_NOT_SUPPORTED = 1;

    /**
	 * If getting the loader object fails
	 */
    public static final int GET_LOADER_FAILED = 2;

	 /**
	 * if the operation requested is failed
	 */
    public static final int OPERATION_FAILED = 3;

    public static final int RESOURCEPOOL_NOT_AVAILABLE = 4;

    /**
	 * Constructs a GirgitException object
	 */
    public GirgitException() {
		super();
	}

    public GirgitException(final int exceptionId, final String message) {
        super(message);
		this.exceptionID = exceptionId;
	}

   	public GirgitException(final int exceptionId) {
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

		String ErrMsg = null;


		switch (exceptionID) {

			case RESOURCEPOOL_BUSY:
				ErrMsg = "RESOURCEPOOL_BUSY";
				break;

			case OPERATION_NOT_SUPPORTED:
				ErrMsg = "OPERATION_NOT_SUPPORTED";
				break;

			case GET_LOADER_FAILED:
				ErrMsg = "GET_LOADER_FAILED";
				break;

			case OPERATION_FAILED:
				ErrMsg = "OPERATION_FAILED";
				break;

			case RESOURCEPOOL_NOT_AVAILABLE:
				ErrMsg = "RESOURCEPOOL_NOT_AVAILABLE";
				break;

			default:
				ErrMsg = "Incorrect Exception ID";
				break;
			}

		return ErrMsg;
	}
}

