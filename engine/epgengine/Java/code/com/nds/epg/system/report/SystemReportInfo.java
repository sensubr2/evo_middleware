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
 *  File Name           :  SystemReportInfo.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.system.report;

/**
 * <code> SystemReportInfo </code> provides an interface to the application
 * to get the system report details.
 */

public interface SystemReportInfo {

	/**
	 * Response status OK indicates report is available for application.
	 * Application can fetch the response using {@link #getReport()}
	 */
	public static final int OK = 0;

	/**
	 * Response status ASYNC indicates report generation is pending
	 * and application will receive the report via {@link #SystemReportListener}
	 */
	public static final int ASYNC = 1;

	/**
	 * Interface to get the report status.
	 *
	 * @return status
	 * 		Possible values are {@value #OK} and {@value #ASYNC}
	 */
	public int getReportStatus();

	/**
	 * Interface to get request ID.
	 *
	 * This is the unique ID returned in case of async response
	 * Application has to compare this request ID with the request ID in
	 * <code>{@link #SystemReportInfo}</code> object returned in {@link #SystemReportListener}. 
	 * <note>The request Id will be non zero in case the report is generated asynchronously.</note>
	 *
	 * @return requestId
	 */
	public int getRequestId();

	/**
	 * Interface get the system health/status report as a string.
	 *
	 * This function should be called only if {@link #getReportStatus()} returns {@link #OK}
	 *
	 * @return response string object
	 *
	 * @throws {@link SystemReportException#DATA_NOT_AVAILABLE}
	 * 			if this method is invoked when {@link #getReportStatus()} has
	 * 			returned {@value #ASYNC}
	 */
	public String getReport() throws SystemReportException;
}
