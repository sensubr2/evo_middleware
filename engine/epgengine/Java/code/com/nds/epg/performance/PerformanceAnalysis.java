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
 *  File Name           :  PerformanceAnalysis.java                            	*
 *  Author              :  Ajayk                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various          				*
 *                      :  performance measurement                       		*
 *                                                                             	*
 ********************************************************************************
*/

package com.nds.epg.performance;

import com.nds.core.epg.performance.PerformanceAnalysisImpl;
import com.nds.epg.si.service.ServiceLocator;

public abstract class PerformanceAnalysis {
	
	
	/*
	 * Private static instance of the PerformanceAnalysis
	 */
	private static PerformanceAnalysis _Instance = null;
	
	public static PerformanceAnalysis getInstance() {
		if (_Instance == null) {
			_Instance = new PerformanceAnalysisImpl();
		}
		return _Instance;
	}

	/*
	 * This method is used to get Bootup Time i.e. time taken for the first
	 * video frame decode. channel tuned must have AV
	 *
	 * @Return 0 if tuned channel have no AV
	 */
	public abstract int getBootUpTime();

	/*
	 * ServiceLocator required to set before tuning a channel
	 *
	 * @parameter ServiceLocator - locator of the service to which tuning to be performed
	 */
	public abstract void setChannelChangeRequest(ServiceLocator serLocator);



	/*
	 * To measure the channel change time
	 *
	 * ServiceLocator required to match with the stored locator
	 * @parameter ServiceLocator - locator of the service for which time is measured
	 *
	 * @Return time taken to change the channel( must set
	 * setChannelChangeRequest before calling this method )
	 */
	public abstract int getChannelChangeTime(ServiceLocator serLocator);

}
