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
 *  File Name           :  RequestData.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.system.report;

import com.nds.core.epg.system.report.RequestDataImpl;

/**
 * The <code> RequestData </code> provides interface to application to
 * set it's own data and error information received from Engine.
 * The information set here will be a part of system report URL/string.
 *
 * <p>
 * <b>Application needs to perform following steps if it is interested
 * in generating error specific system report
 * </b>
 * <i>
 * Application gets the RequestData object
 * 	RequestData requestData = RequestData.getRequestData()
 * Application sets the errorID
 * 	requestData.setErrorID(errorId)
 * Application can set application data and error source using
 * 	requestData.setAppData(String) and requestData.setErrorSource(int)
 * </i>
 * </p>
 *
 * <p>
 * <b>Application needs to perform  following steps if it is interested in
 * generic system report.
 * </b>
 *
 * <i>
 * Application gets the RequestData object
 * 	RequestData requestData = RequestData.getRequestData()
 * Application can set flagMask if looking for additional information,
 * default system information will always be there in report
 * 	requestData.setReportFlags(int)
 * Application can set application data
 * 	requestData.setAppData(String)
 * </i>
 * <note>
 * Application should not call {@link #setErrorID(int)} and {@link #setErrorSource(int)}
 * in this case.
 * </note>
 * </p>
 *
 * Application has to set listener in all cases.
 * {@link RequestData#registerListener(SystemReportListener)}
 *
 */

public abstract class RequestData {

	/**
	 * IP status flag.
	 */
	public static final int SYS_REQUEST_FLAG_IP_STATUS = 1;

	/**
	 * Method to get the <code>RequestData</code> object
	 * @return the RequestData object
	 */
	public static RequestData getRequestData() {
		return new RequestDataImpl();
	}

	/**
	 * Interface to set additional info if any by application.
	 * <Note> For example OSD ID </Note>
	 *
	 * @param data
	 * 			Application specific data
	 *
	 * @throws IllegalArgumentException
	 * 			If the input string passed is NULL.
	 */
	public abstract void setAppData(String data);

	/**
	 * Interface to set error Id which was received by application in it's
	 * previous failed operation. For example refer
	 * {@link #SearchFailureResponse.java} for error id and error source
	 *
	 * System report URL/String info created based on this errorId.
	 * Application should use this method when error specific system report is required.
	 *
	 * @param errorId
	 *
	 * @throws IllegalArgumentException
	 * 			If the negative value is passed.
	 */
	public abstract void setErrorID(int errorId);

	/**
	 * Interface to set error source which was received by application in
	 * it's previous failed operation. For example refer
	 * {@link #SearchFailureResponse.java} for error id and error source
	 *
	 * @param errorSource
	 *
	 * @throws IllegalArgumentException
	 * 			If the negative value is passed.
	 */
	public abstract void setErrorSource(int errorSource);

	/**
	 * Method to set information flags. Application can set mask of required flags.
	 * System report URL/string will have additional system information based on this flagMask.
	 * Application can use this method when it wants to generate generic system report
	 * which is not specific to any error.
	 *
	 * Supported values are
	 * {@link #SYS_REQUEST_FLAG_IP_STATUS}
	 *
	 * <b> If {@link #setErrorID(int)} is used then value set using 
	 * {@link #setReportFlags(int)} will be ignored. </b>
	 *
	 * @param flag
	 *
	 * @throws IllegalArgumentException
	 * 		if invalid flag value passed.
	 */
	public abstract void setReportFlags(int flag);

	/**
	 * Interface to register {@link #SystemReportListener} listener.
	 *
	 * @implNote As of now this implementation/support is not available
	 *
	 * In case of async response application will be notified
	 * {@link #SystemReportInfo} object through this registered listener.
	 * If response is sync this listener will not be invoked from engine.
	 *
	 * @param listener
	 *
	 * @see SystemReportInfo
	 */
	public abstract void registerListener(SystemReportListener listener);

	/**
	 * It returns error id set previously using {@link #setErrorID(int)}
	 *
	 * @return errorId
	 */
	public abstract int getErrorId();

	/**
	 * It returns error source set previously using {@link #setErrorSource(int)}
	 *
	 * @return errorSource
	 */
	public abstract int getErrorSource();

	/**
	 * It returns application data set previously using {@link #setAppData(String)}
	 *
	 * @return string data
	 */
	public abstract String getAppData();

	/**
	 * It returns flags set previously using {@link #setReportFlags(int)}
	 *
	 * @return flags
	 */
	public abstract int getReportFlags();
}
