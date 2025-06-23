//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  SearchFailureReason.java
 *  Author              :  Loganathan Ramdass
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * The <code>SearchFailureReason</code> interface provide application information about
 * the search failure reasons.
 * 
 * @see GlobalSearchListener
 * 
 */
public interface SearchFailureReason {

	/**
	 * Search Failure Reason None.
	 * 
	 * <p>
	 * This failure reason will be returned to application when there is no search
	 * failure. <br>
	 * <B>NOTE:</B> This status will be returned to application for global search
	 * only.
	 * </p>
	 */
	public static final byte REASON_NONE = 0;

	/**
	 * Search Failure Reason Unknown.
	 * 
	 * <p>
	 * This failure reason will be returned to application when the failure reason
	 * is unknown. <br>
	 * <B>NOTE:</B> This status will be returned to application for global search
	 * only.
	 * </p>
	 */
	public static final byte REASON_UNKNOWN = 1;

	/**
	 * Search Failure Reason Server Down.
	 * 
	 * <p>
	 * This failure reason will be returned to application when the failure is due to
	 * server down. <br>
	 * <B>NOTE:</B> This status will be returned to application for global search
	 * only.
	 * </p>
	 */
	public static final byte REASON_SERVER_DOWN = 2;

	/**
	 * Search Failure Reason Empty List.
	 * 
	 * <p>
	 * This failure reason will be returned to application when the failure is due to
	 * empty list. <br>
	 * <B>NOTE:</B> This status will be returned to application for global search
	 * only.
	 * </p>
	 */
	public static final byte REASON_EMPTY_LIST = 3;
}
//[FEATURE_GLOBAL_SEARCH_END]//
