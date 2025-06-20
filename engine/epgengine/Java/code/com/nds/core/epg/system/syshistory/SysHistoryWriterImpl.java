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
 *  File Name           :  SysHistoryWriterImpl.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implements the SysHistoryWriter class         	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.syshistory;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.syshistory.SysHistoryException;
import com.nds.epg.system.syshistory.SysHistoryWriter;
import com.nds.epg.system.syshistory.SysHistoryManager;


/**
 * <p>
 * <code>SysHistoryWriterImpl</code> implements the SysHistoryWriter class
 * </p>
 */
public class SysHistoryWriterImpl extends SysHistoryWriter {

	private String clientName;
	private String text;
	private int severity;

	public SysHistoryWriterImpl(String clientName) {
		this.clientName = new String(clientName);
	}

	public void setSeverity(int severity) {
		if ( (severity < SysHistoryManager.RECORD_SEVERITY_TYPE_NONE) || severity > SysHistoryManager.RECORD_SEVERITY_TYPE_CRITICAL){
			throw new IllegalArgumentException();
		}
		this.severity = severity;
	}

	public void setText(String text) {
		if ( text == null ){
			throw new IllegalArgumentException();
		}
		this.text = new String(text);
	}

	public void writeRecord() throws SysHistoryException {
		final int ret = natLogText();
		if( ret != SysHistoryManager.API_STATUS_SUCCESS ) {
			throw new SysHistoryException(ret);
		}
	}

	public int getSeverity() {
		return severity;
	}

	public String getText() {
		return text;
	}

	private native int natLogText();
}
