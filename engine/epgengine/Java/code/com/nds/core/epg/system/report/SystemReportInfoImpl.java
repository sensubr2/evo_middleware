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
 *  Task/Module Name    :  com.nds.core.epg.system.report
 *  File Name           :  SystemReportInfoImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.system.report;

import com.nds.epg.system.report.SystemReportException;
import com.nds.epg.system.report.SystemReportInfo;

public class SystemReportInfoImpl implements SystemReportInfo {

	private String systemReport;
	private int status;
	private int requestId;

	public SystemReportInfoImpl() {
		/*empty constructor */
	}

	protected SystemReportInfoImpl(int status, int requestId, String report) {
		this.status = status;
		this.requestId = requestId;
		this.systemReport = report;
	}

	public int getReportStatus() {
		return status;
	}

	public int getRequestId() {
		return requestId;
	}

	public String getReport() throws SystemReportException {
		if (systemReport == null) {
			throw new SystemReportException(SystemReportException.DATA_NOT_AVAILABLE);
		}
		return systemReport;
	}

}
