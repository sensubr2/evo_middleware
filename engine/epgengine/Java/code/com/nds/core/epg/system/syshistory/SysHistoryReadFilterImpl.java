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
 *  File Name           :  SysHistoryReadFilterImpl.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Implementation for the read filter class        	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.syshistory;

import com.nds.epg.system.syshistory.SysHistoryReadFilter;

/**
 * <p>
 * <code>SysHistoryReadFilterImpl</code> implements <code> SysHistoryReadFilter </code>
 * </p>
 */

public class SysHistoryReadFilterImpl extends SysHistoryReadFilter {
	private int baseSeverity;

	public void setBaseSeverity(int baseSeverity) {
		this.baseSeverity = baseSeverity;
	}

	public int getBaseSeverity() {
		return baseSeverity;
	}
}
