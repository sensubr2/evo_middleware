/* *****************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************
 *                                                                             *
 *  Project Name        :  EPGEngine                                           *
 *  Task/Module Name    :  com.nds.epg.system                                  *
 *  File Name           :  CNRInfoImpl.java                          		   *
 *  Author              :  Sandesh Mainkar                              	   *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :  Provides information on the CNR values 			   *	
 *  					   defined for the target 						   *
 *                                                                             *
 ******************************************************************************/

package com.nds.core.epg.system;

import com.nds.epg.system.CNRInfo;

/**
 * <code> CNRInfoImpl </code> Interface to retrieve the CNR values defined
 * 	for a particular target {@link ClientProfile}.
 * <p>
 * This interface provides methods to get the information of the CNR values<br>
 * </p>
 */

public class CNRInfoImpl implements CNRInfo {

	private int CnrThresholdValue;
	private int cnrMonitorTimeoutValue;
	private int cnrMaxValue;
	private int cnrMinValue;
	
	public CNRInfoImpl() {
		this.CnrThresholdValue = 0;
		this.cnrMonitorTimeoutValue = 0;
		this.cnrMaxValue = 0;
		this.cnrMinValue = 0;
	}

	public int getCNRThresholdValue() {
		return CnrThresholdValue;
	}

	public int getCNRMonitorTimeoutValue() {
		return cnrMonitorTimeoutValue;
	}

	public int getCNRMaxValue() {
		return cnrMaxValue;
	}

	public int getCNRMinValue() {
		return cnrMinValue;
	}

	
	
}
