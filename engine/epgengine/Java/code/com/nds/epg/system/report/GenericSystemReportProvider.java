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
 *  File Name           :  GenericSystemReportProvider.java
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.system.report;

import com.nds.core.epg.system.report.GenericSystemReportProviderImpl;

/**
 * <code>GenericSystemReportProvider</code> class abstracts generic system report
 * functionalities.
 * <strong>Please note</strong><br>
 * This class will provide generic system report based on report flag set
 * using {@link RequestData#setReportFlags(int)}.This will not have error specific report.
 * For error specific system report application has to refer interface specific to
 * package which has thrown error.
 * </br>
 * <p>
 * <h4>Application has to follow below steps to generate the system report</h4>
 *
 * Application has to create GenericSystemReportProvider using
 * {@link GenericSystemReportProvider#getGenericSystemReportProvider()}
 *
 * Application has to create RequestData using
 * {@link RequestData#getRequestData()} and has to set the required data
 * follow the steps mentioned in RequestData interface for generating
 * generic system report.
 *
 * Now application can get the system report using method
 * {@link #getSystemReport(RequestData)}.
 * </p>
 *
 * @see SystemReportInfo
 * 		Details about how to extract system report
 *
 */
public abstract class GenericSystemReportProvider {

	/**
	 * Method to get instance of GenericSystemReportProvider
	 *
	 * @return GenericSystemReportProvider
	 */
	public static GenericSystemReportProvider getGenericSystemReportProvider() {
		return new GenericSystemReportProviderImpl();
	}

	/**
	 * Method to generate the generic system report.
	 *
	 * @param requestData
	 * 		RequestData object
	 * @return SystemReportInfo
	 * 		SystemReportInfo object which will have requested report
	 *      In case {@link SystemReportInfo#getReportStatus()} returns {@link SystemReportInfo#ASYNC}
	 *      another ResponseInfo objected will be given via previously registered listener
	 *      {@link #SystemReportListener}
	 * @throws SystemReportException
	 * 		If failed to generate system report
	 * @throws IllegalArgumentException
	 * 		if null requestData passed
	 */
	public abstract SystemReportInfo getSystemReport(RequestData requestData) throws SystemReportException;
}
