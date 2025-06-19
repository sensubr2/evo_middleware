/****************************************************************************
 *  Copyright (c) 2019 Synamedia. All rights reserved
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.system.report
 *  File Name           :  SystemReportListener.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.system.report;

/**
 * <p>
 * <code>SystemReportListener</code> is registered by EPG to receive
 *  system report asynchronously.
 * </p>
 * @author basakuma
 *
 */
public interface SystemReportListener {

	/**
	 * Callback thorough which engine notifies the application 
	 * about the system report response 
	 * 
	 * @param responseInfo
	 * 			<code>ResponseInfo</code> object that relates to
	 * 			system report.
	 */
	public void notifyResponseInfo(SystemReportInfo responseInfo);
}
