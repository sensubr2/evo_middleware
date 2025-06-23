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
 *  File Name           :  SysHistoryWriter.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with syshistory writer             	          	    *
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
 * <code>SysHistoryWriter</code> interface used to write the record to the
 * configured device. 
 * </p>
 */
public abstract class SysHistoryWriter {
	/**
	 * Method to set the severity of the record.
	 *
	 * @param severity
	 *            Severity {refer SysHistoryManager for severity value}
	 *
	 * @throws IllegalArgumentException
	 *             when severity is invalid.
	 */
	public abstract void setSeverity(int severity);

	/**
	 * Method to set the severity of the record.
	 *
	 * @param text
	 *            Text message to record
	 *
	 * @throws IllegalArgumentException
	 *             when text is null or empty.
	 */	
	public abstract void setText(String text);

	/**
	 * Method to write the record to the configured device.
	 *
	 * @throws SysHistoryException
	 *             {@link SysHistoryException#NOT_OK} when failed to write.
	 */
	public abstract void writeRecord() throws SysHistoryException;

	/**
	 * Method to get the text data which is set previously using {@link #setText}.
	 *
	 * @return text data
	 */
	public abstract String getText();

	/**
	 * Method to get the severity which is set previously using {@link #setSeverity}.
	 *
	 * @return severity
	 */
	public abstract int getSeverity();

}
