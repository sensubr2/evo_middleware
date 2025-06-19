/****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.metadata
 *  File Name           :  MetadataRequestStatusImpl.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.core.epg.metadata;

import com.nds.epg.metadata.MetadataRequestStatus;
//[FEATURE_SYSTEM_HEALTH_REPORT_START]//
import com.nds.core.epg.system.report.SystemReportInfoImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.report.RequestData;
import com.nds.epg.system.report.SystemReportException;
import com.nds.epg.system.report.SystemReportInfo;
//[FEATURE_SYSTEM_HEALTH_REPORT_END]//

public class MetadataRequestStatusImpl implements
		MetadataRequestStatus {

	private String errorDesc;
	private int errorCode;
	private int errorSource;
	private byte status;

	/**
	 * Parameterized constructor.
	 * 
	 * @param status
	 *            Status of the request i.e. SUCCESS or FAILURE.
	 * @param errorCode
	 *            If status is FAILURE then appropriate error code corresponding
	 *            to the cause of error will be provided.
	 * @param errorSource
	 *            If status is FAILURE then the source of error will be
	 *            provided.
	 * @param errDesc
	 *            If status is FAILURE then the description of error will be
	 *            provided.
	 */
	protected MetadataRequestStatusImpl(final byte status, final int errorCode,
			final int errorSource, final String errDesc) {
		this.status = status;
		this.errorCode = errorCode;
		this.errorSource = errorSource;
		this.errorDesc = errDesc;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getStatus()
	 */
	public byte getStatus() {
		return this.status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getErrorCode()
	 */
	public int getErrorCode() {
		return this.errorCode;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getErrorSource()
	 */
	public int getErrorSource() {
		return this.errorSource;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.metadata.MetadataRequestStatus#getErrorDescription()
	 */
	public String getErrorDescription() {
		return this.errorDesc;
	}

//[FEATURE_SYSTEM_HEALTH_REPORT_START]//
	public SystemReportInfo getSystemReport(RequestData requestData) throws SystemReportException {

		if (requestData == null) {
			throw new IllegalArgumentException();
		}

		SystemReportInfo reportInfo = new SystemReportInfoImpl();
		final int status = natGetSystemReport(requestData, reportInfo);

		if (status != JNI.OK) {
			throw new SystemReportException(status);
		}

		return reportInfo;
	}

	private static native int natGetSystemReport(RequestData requestData, SystemReportInfo reportInfo);
//[FEATURE_SYSTEM_HEALTH_REPORT_END]//
}
