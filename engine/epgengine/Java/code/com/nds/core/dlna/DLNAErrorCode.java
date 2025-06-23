/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  
 *  File Name           :  DLNAErrorCode.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * Interface to provide the Error occurred in lower layer UPnP / DLNA operation.
 * Application can fetch Error ID & OperarionCode for the corresponding Error
 * occurred in system.
 */

public class DLNAErrorCode {
	/**
	 * Constant to indicate that an error has occurred in a Device Discovery
	 * OPERATION.
	 */
	public static final int DLNA_ERROR_OPERATION_TYPE_DISCOVERY = 0;

	/**
	 * Constant to indicate that an error has occurred in a Browse OPERATION.
	 */
	public static final int DLNA_ERROR_OPERATION_TYPE_BROWSE = 1;

	/**
	 * Constant to indicate that an error has occurred in a Search OPERATION.
	 */
	public static final int DLNA_ERROR_OPERATION_TYPE_SEARCH = 2;

	/**
	 * Constant to indicate that an error has occurred in a Generic UPnP
	 * OPERATION.
	 */
	public static final int DLNA_ERROR_OPERATION_TYPE_GENERIC = 3;

	/**
	 * Error ID denoting the error occurred in lower layer.
	 */
	private int id;

	/**
	 * Type of the Operation performed, which resulted in error.
	 */
	private int operationCode;

	protected DLNAErrorCode() {
		// For restricting creation of object outside this package.
	}

	/**
	 * Default constructor.
	 * 
	 * @param id
	 *            Error ID
	 * @param operationCode
	 *            Operarion type
	 */
	protected DLNAErrorCode(int id, int operationCode) {
		this.id = id;
		this.operationCode = operationCode;
	}

	/**
	 * @return int Error ID
	 */
	public int getId() {
		return this.id;
	}

	/**
	 * @return int Denotes the type of Operation which resulted in Error.
	 *         Possible values are
	 *         {@link DLNAErrorCode#DLNA_ERROR_OPERATION_TYPE_DISCOVERY},
	 *         {@link DLNAErrorCode#DLNA_ERROR_OPERATION_TYPE_BROWSE},
	 *         {@link DLNAErrorCode#DLNA_ERROR_OPERATION_TYPE_SEARCH},
	 *         {@link DLNAErrorCode#DLNA_ERROR_OPERATION_TYPE_GENERIC}
	 */
	public int getOperationCode() {
		return this.operationCode;
	}
}
//[FEATURE_MEDIA_EXTENDER_END]//