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
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  XTVSortType.java	                					*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various XtvSI module	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1.1.0  $$Author:   satisha  $$Date:   Apr 13 2007 19:38:44  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.xtvsi;

import com.nds.epg.appbase.SortType;

/**
 * Interface provides the Xtv Sort types.
 */

public interface XTVSortType extends SortType {

	/**
	 * Sort by VCR copy index.
	 */
	public static final int VCR_COPY_INDEX = 101;
	/**
	 * Sort events according to Event Duration, in ascending order. This sort
	 * type is supported for Disk event.
	 */
	public static final int DURATION_ASCENDING = 102;

	/**
	 * Sort events according to Event Duration, in descending order. This sort
	 * type is supported for Disk event.
	 */
	public static final int DURATION_DESCENDING = 103;
	/**
	 * Sort XTV events based on channel name, in alphanumeric order. Presently
	 * this sort type is supported only for XTV event.
	 */
	public static final int CHANNEL_NAME_0_Z = 104;
}
