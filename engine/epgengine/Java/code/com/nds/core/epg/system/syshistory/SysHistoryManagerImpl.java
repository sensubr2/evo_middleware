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
 *  File Name           :  SysHistoryManagerImpl.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager impl class for the sys history 	          	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.syshistory;

import com.nds.epg.system.syshistory.SysHistoryException;
import com.nds.epg.system.syshistory.SysHistoryManager;
import com.nds.epg.system.syshistory.SysHistoryReader;
import com.nds.epg.system.syshistory.SysHistoryWriter;

/**
 * <code>SysHistoryManagerImpl</code> implements the SysHistoryManager class
 *
 */
public class SysHistoryManagerImpl extends SysHistoryManager {

	public SysHistoryReader createReader(String clientName) throws SysHistoryException {
		if ( clientName == null ){
			throw new IllegalArgumentException();
		}
		SysHistoryReader readerObj = new SysHistoryReaderImpl(clientName);
		return readerObj;
	}

	public SysHistoryWriter createWriter(String clientName) throws SysHistoryException {
		if ( clientName == null ){
			throw new IllegalArgumentException();
		}
		SysHistoryWriter writerObj = new SysHistoryWriterImpl(clientName);
		return writerObj;
	}
}
