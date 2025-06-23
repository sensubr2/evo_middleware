/* ******************************************************************************
 *           Copyright (c) 2014       : Cisco                                   *
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	* 
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.diagnostics                 				*
 *  File Name           :  AMSDiagnosticsInfo.java	                            *
 *  Author              :  Goutam Hegde                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface					                        *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.diagnostics;

/**
 * <p>
 * <code>AMSDiagnosticsInfo</code> Interface provides information related to AMS
 * (Audience Measurement System).
 * </p>
 */
public interface AMSDiagnosticsInfo {

	/**
	 * Method to return AMS enable status.
	 * 
	 * @return boolean value. True means enabled and false means disabled.
	 */
	public boolean isEnableStatus();

	/**
	 * Method to return the last forwarded time in UTC.
	 * 
	 * @return last forwarded time.
	 */
	public long getLastForwardedTime();

	/**
	 * Method to return the last forwarded status.
	 * 
	 * @return boolean value. True means success and false means failed.
	 */
	public boolean isLastForwardedStatusSuccess();
}

