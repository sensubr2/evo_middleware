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
 *  File Name           :  GenericSystemReportProviderImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.system.report;

import com.nds.epg.appbase.JNI;
import com.nds.epg.system.report.GenericSystemReportProvider;
import com.nds.epg.system.report.RequestData;
import com.nds.epg.system.report.SystemReportException;
import com.nds.epg.system.report.SystemReportInfo;

public class GenericSystemReportProviderImpl extends GenericSystemReportProvider {

	public SystemReportInfo getSystemReport(RequestData requestData) throws SystemReportException {
		if (null == requestData) {
			throw new IllegalArgumentException();
		}

		SystemReportInfo reportInfo = new SystemReportInfoImpl();
		final int status = natGetSysReport(requestData, reportInfo);

		if (status != JNI.OK) {
			throw new SystemReportException(status);
		}
		return reportInfo;
	}

	private static native int natGetSysReport(RequestData requestData,
			SystemReportInfo reportInfo);

}
