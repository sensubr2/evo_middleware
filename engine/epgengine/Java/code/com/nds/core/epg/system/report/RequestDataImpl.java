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
 *  File Name           :  RequestDataImpl.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.system.report;

import com.nds.epg.system.report.RequestData;
import com.nds.epg.system.report.SystemReportInfo;
import com.nds.epg.system.report.SystemReportListener;

public class RequestDataImpl extends RequestData {

	private SystemReportResponseHandler asyncResponseHandler;
	private String appData;
	private int errorSource;
	private int errorId;
	private int flag;

	/* default constructor */
	public RequestDataImpl() {
		asyncResponseHandler = null;
		flag = 0;
	}

	/*
	 * Set error ID for which report has to be made.
	 *
	 * @see com.nds.epg.system.report.RequestData#setErrorID(int)
	 */
	public void setErrorID(int errorId) {
		this.errorId = errorId;
	}

	/*
	 * Set error report
	 * @see com.nds.epg.system.report.RequestData#setErrorSource(int)
	 */
	public void setErrorSource(int errorSource) {
		this.errorSource = errorSource;
	}

	/*
	 * @see com.nds.epg.system.report.RequestData#getErrorId()
	 */
	public int getErrorId() {
		return errorId;
	}

	/*
	 * @see com.nds.epg.system.report.RequestData#getErrorSource()
	 */
	public int getErrorSource() {
		return errorSource;
	}

	/*
	 * @see com.nds.epg.system.report.RequestData#setAppData(String data)
	 */
	public void setAppData(String data) {
		if (null == data) {
			throw new IllegalArgumentException();
		}
		this.appData = data;
	}

	/*
	 * @see com.nds.epg.system.report.RequestData#getAppData()
	 */
	public String getAppData() {
		return appData;
	}

	/*
	 * @see com.nds.epg.system.report.RequestData#setReportFlags()
	 */
	public void setReportFlags(int flag) {
		if (flag != SYS_REQUEST_FLAG_IP_STATUS) {
			throw new IllegalArgumentException();
		}
		this.flag = flag;
	}

	/*
	 * @see com.nds.epg.system.report.RequestData#getReportFlags()
	 */
	public int getReportFlags() {
		return flag;
	}

	/*
	 * @see com.nds.epg.system.report#registerListener(SystemReportListener)
	 */
	public void registerListener(SystemReportListener listener) {

		if (listener == null) {
			throw new IllegalArgumentException();
		}

		if (asyncResponseHandler == null) {
			asyncResponseHandler = new SystemReportResponseHandler(listener);
		}
	}

	/*
	 * private system report listener to handle async response
	 */
	private class SystemReportResponseHandler {
		/*
         * Listener for notifying application
         */
        private SystemReportListener reportListener = null;

		public void systemReport(final int requestId, final String report) {
        	if (reportListener != null) {
        		SystemReportInfo responseInfo = new SystemReportInfoImpl(SystemReportInfo.OK, requestId, report);
        		reportListener.notifyResponseInfo(responseInfo);
        	}
        }

        protected SystemReportResponseHandler(final SystemReportListener listener) {
        	this.reportListener = listener;
        }
	}
}
