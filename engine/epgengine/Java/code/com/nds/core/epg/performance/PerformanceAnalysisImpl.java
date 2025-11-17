/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  Performance                                       	*
 *  Task/Module Name    :  com.nds.epg.erformance								*
 *  File Name           :  PerformanceAnalysisImpl.java                            	*
 *  Author              :  Ajayk                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  functions to deal with various          				*
 *                      :  performance measurement                       		*
 *                                                                             	*
 ********************************************************************************
*/
package com.nds.core.epg.performance;

import com.nds.epg.performance.PerformanceAnalysis;
import com.nds.epg.si.service.ServiceLocator;

public class PerformanceAnalysisImpl extends PerformanceAnalysis {

	public int getBootUpTime() {
		return natGetBootUpTime();

	}

	public void setChannelChangeRequest(ServiceLocator serLocator) {
		natSetChannelChangeRequest(serLocator);
	}

	public int getChannelChangeTime(ServiceLocator serLocator) {
		return natGetChannelChangeTime(serLocator);

	}

	private static native int natGetBootUpTime();

	private static native void natSetChannelChangeRequest(ServiceLocator serLocator);

	private static native int natGetChannelChangeTime(ServiceLocator serLocator);
}
