/* ******************************************************************************
 *           Copyright (c) 2018       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.syshistory								*
 *  File Name           :  SysHistoryReadFilter.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Read filter object				          	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.syshistory;

/**
 * <p>
 * <code>SysHistoryReadFilter</code> interface are used to filter the content
 * Retrieval.
 * </p>
 */

public abstract class SysHistoryReadFilter extends SysHistoryFilter {

	/**
	 * Method to set the base severity. If the user has selected and will return the log with
	 *    equal and greater severity
	 * <code>SysHistoryManager.RECORD_SEVERITY_TYPE_INFO</code> then
	 * <code>SysHistoryManager.RECORD_SEVERITY_TYPE_INFO</code> and
	 * <code>SysHistoryManager.RECORD_SEVERITY_TYPE_DEBUG</code>,
	 * <code>SysHistoryManager.RECORD_SEVERITY_TYPE_WARNING</code>,
	 * <code>SysHistoryManager.RECORD_SEVERITY_TYPE_ERROR</code> and
	 * <code>SysHistoryManager.RECORD_SEVERITY_TYPE_CRITICAL</code> will be
	 * included.
	 *
	 * @param baseSeverity
	 *            baseSeverity refer
	 *            {@link SysHistoryManager#RECORD_SEVERITY_TYPE_INFO},
	 *            {@link SysHistoryManager#RECORD_SEVERITY_TYPE_DEBUG},
	 *            {@link SysHistoryManager#RECORD_SEVERITY_TYPE_ERROR},
	 *            {@link SysHistoryManager#RECORD_SEVERITY_TYPE_WARNING},
	 *            {@link SysHistoryManager#RECORD_SEVERITY_TYPE_CRITICAL}
	 *
	 * @throws IllegalArgumentException
	 *             when baseSeverity is invalid.
	 */
	public abstract void setBaseSeverity(int baseSeverity);

	/**
	 * Method to get the base severity.
	 * 
	 * returns severit which was set by setBaseSeverity
	 * @return baseSeverity {@link SysHistoryManager#RECORD_SEVERITY_TYPE_INFO},
	 *         {@link SysHistoryManager#RECORD_SEVERITY_TYPE_DEBUG},
	 *         {@link SysHistoryManager#RECORD_SEVERITY_TYPE_ERROR},
	 *         {@link SysHistoryManager#RECORD_SEVERITY_TYPE_WARNING},
	 *         {@link SysHistoryManager#RECORD_SEVERITY_TYPE_CRITICAL}
	 */
	public abstract int getBaseSeverity();
}
