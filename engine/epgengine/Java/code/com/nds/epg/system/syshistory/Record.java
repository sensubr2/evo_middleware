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
 *  File Name           :  Record.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Record data class 	          	    *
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
 * <code>Record</code> data class which holds the information related to the
 * line record
 * </p>
 */
public class Record {
	private String clientName;
	private String textData;
	private int date;
	private int severity;

	/**
	 * Method to get the client name
	 * 
	 * @return the clientName
	 */
	public String getClientName() {
		return clientName;
	}

	/**
	 * Method to get the UTC date and time
	 * 
	 * @return the date
	 */
	public int getDate() {
		return date;
	}

	/**
	 * Method to get the severity
	 * 
	 * @return the severity
	 */
	public int getSeverity() {
		return severity;
	}

	/**
	 * Method to get the text data
	 * 
	 * @return the textData
	 */
	public String getTextData() {
		return textData;
	}
}
