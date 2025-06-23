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
 *  Project Name        :  EpgEngine                                           	*
 *  Task/Module Name    :  com.nds.core.epg.system								*
 *  File Name           :  ControlErrorCode.java		             			*
 *  Author              :  Baskar A		                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various Control module	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   baskara  $$Date:   Nov 19 2007 19:10:44  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.system;

/**
 * Interface which maps the native Control module related Error codes.
 */

public interface ControlErrorCode {

	/**
	 * If the nvram write fails.
	 */
	public static final int SET_OPERATION_FAILED_ERROR_CODE = -20;

	/**
	 * If the operation is unsupported.
	 */
	public static final int OPERATION_UNSUPPORTED_ERROR_CODE = -21;

	/**
	 * If the parameters are invalid or illegal.
	 */
	public static final int INVALID_PARAMETER_ERROR_CODE = -22;

}

