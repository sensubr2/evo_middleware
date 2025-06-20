/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  MetadataDatabaseResponseEvent.java
 *  Author              :  Sunil Kumar R
 *  Originated          :  
 *
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>MetadataResponseEvent</code> is used to notify the response status for
 * the metadata database requests.
 * 
 * <p>
 * This interface provides application to get the response status object, the
 * response include the database load status, faliure reason and http error code
 * </p>
 * 
 * @see MetadataManager
 * @see MetadataDatabaseRequestListener
 */
public interface MetadataDatabaseResponseEvent {

	/**
	 * Constant for database failure reason of catalog id fetch.
	 */
    public static final int FAILURE_REASON_CATALOG_ID_FETCH_FAILED = 1;
	/**
	 * Constant for database failure reason of OOB.
	 */
	public static final int FAILURE_REASON_OOB_REQUEST_FAILED = 2;
	/**
	 * Constant for database failure reason of config file.
	 */
	public static final int FALURE_REASON_CONFIG_DOWNLOAD_FAILED = 3;
	/**
	 * Constant for database failure reason of db uncompression.
	 */
	public static final int FAILURE_REASON_UNCOMPRESS_FAILED = 4;
	/**
	 * Constant for database failure reason of db download.
	 */
	public static final int FAILURE_REASON_DB_DOWNLOAD_FAILED = 5;
	/**
	 * Constant for database failure reason of storage error.
	 */
    public static final int FAILURE_REASON_STORAGE_ERROR = 6;
	/**
	 * Constant for database failure reason of SI lang change.
	 */
    public static final int FAILURE_REASON_SI_LANG_CHNAGED = 7;
	/**
	 * Constant for database failure reason of db checksum.
	 */
    public static final int FAILURE_REASON_CHECKSUM_FAILED = 8;
	/**
	 * Constant for database failure reason of server response.
	 */
	public static final int FAILURE_REASON_NO_SERVER_RESPONSE = 9;

	/**
	 * Constant for database failure reason of dns failure.
	 */
	public static final int FAILURE_REASON_DNS_RESPONSE_FAILED = 10;
	

	/**
	 * Constant for database failure code of Bad request to server.
	 */
	public static final int FAILURE_CODE_BAD_REQUEST = 400;
	/**
	 * Constant for database failure code of unauthorized access.
	 */
	public static final int FAILURE_CODE_UNAUTHORIZED = 401;
	/**
	 * Constant for database failure code of forbidden access.
	 */
	public static final int FAILURE_CODE_FORBIDDEN = 403;
	/**
	 * Constant for database failure code of content not found in server.
	 */
	public static final int FAILURE_CODE_CONTENT_NOT_FOUND = 404;
	/**
	 * Constant for database failure code of internal server error.
	 */
	public static final int FAILURE_CODE_INTERNEL_SERVER_ERROR = 500;
	/**
	 * Constant for database failure code of request timed out.
	 */
	public static final int FAILURE_CODE_REQUEST_TIMEOUT = 1;
	/**
	 * Constant for database failure code of unknown error.
	 */
	public static final int FAILURE_CODE_UNKNOWN_ERROR = 0;
	/**
	 * Method to get the database load status.
	 * 
	 * @return data base load status. {@link MetadataManager#DATABASE_LOADED} or
	 *         {@link MetadataManager#DATABASE_LOADED},
	 *         {@link MetadataManager#DATABASE_DOWNLOAD_STATUS_UNDEF}
	 *         {@link MetadataManager#ENC_DATABASE_NOT_LOADED}
	 *         {@link MetadataManager#UXP_DATABASE_NOT_LOADED}
	 */
	public int getLoadStatus();

	/**
	 * Method to get failure reason in case the database is not loaded.
	 * 
	 * @return data base load failure status. possible values are
	 *         {@link #FAILURE_REASON_CATALOG_ID_FETCH_FAILED},
	 *         {@link #FAILURE_REASON_OOB_REQUEST_FAILED},
	 *         {@link #FALURE_REASON_CONFIG_DOWNLOAD_FAILED},
	 *         {@link #FAILURE_REASON_UNCOMPRESS_FAILED},
	 *         {@link #FAILURE_REASON_DB_DOWNLOAD_FAILED},
	 *         {@link #FAILURE_REASON_STORAGE_ERROR},
	 *         {@link #FAILURE_REASON_SI_LANG_CHNAGED},
	 *         {@link #FAILURE_REASON_CHECKSUM_FAILED},
	 *         {@link #FAILURE_REASON_NO_SERVER_RESPONSE}
	 */
	public int getFailureReason();

	/**
	 * Method to get failure error code in case the database is not loaded.
	 * 
	 * @return data base load failure error code. possible values are
	 *         {@link #FAILURE_CODE_BAD_REQUEST},
	 *         {@link #FAILURE_CODE_UNAUTHORIZED},
	 *         {@link #FAILURE_CODE_FORBIDDEN},
	 *         {@link #FAILURE_CODE_CONTENT_NOT_FOUND},
	 *         {@link #FAILURE_CODE_INTERNEL_SERVER_ERROR},
	 *         {@link #FAILURE_CODE_REQUEST_TIMEOUT},
	 *         {@link #FAILURE_CODE_UNKNOWN_ERROR},
	 */
	public int getFailureCode();
}
