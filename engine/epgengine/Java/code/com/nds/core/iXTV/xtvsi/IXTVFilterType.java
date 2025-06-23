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
 *  Project Name        :  NDS Core EPG Engine                                            	*
 *  Task/Module Name    :  com.nds.core.iXTV.xtvsi									*
 *  File Name           :  iXTVFilterType.java	              					*
 *  Author              :                                         	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface provides the Xtv filter types.	       	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.4  $$Author:   sujaln  $$Date:   Jun 25 2007 16:33:52  $ 	*
 *                                                                             	*
 ****************************************************************************** */


package com.nds.core.iXTV.xtvsi;

//[FEATURE_IXTV_START]//
/**
 * Interface provides the XTV filter types.
 */

public interface IXTVFilterType {
	/**
	 * No Filter was applied.
	 */
	public static final int NONE = 0;

	/**
	 * Filter all the XPUSH items those are present on the disk which are fully
	 * recorded.
	 *
	 */
	public static final int XPUSH = 26;

	/**
	 * Filter all viewed XPUSH events present on the disk.
	 *
	 */
	public static final int XPUSH_VIEWED = 34;

	/**
	 * Filter all non viewed XPUSH events present on the disk.
	 *
	 */
	public static final int XPUSH_NOT_VIEWED = 35;


}
//[FEATURE_IXTV_END]//

