/* ******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.ppm										*
 *  File Name           :  RecordReasonCode.java 								*
 *  Author              :  SHIV KEDIA                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to detailed about record reason codes.    	*
 *                      :                                                      	*
 ****************************************************************************** */
package com.nds.epg.ppm;

import com.nds.core.iXTV.xtvsi.IRecordReasonCode;

/**
 * <code>RecordReasonCode</code>Interface Provides the values of the Recording
 * Failed reason. This is used to know the reason when the planner event status
 * is partial recording or Failed recording.
 */

public interface RecordReasonCode extends IRecordReasonCode {

	/**
	 * The recording is failed because the event was moved past to the current
	 * time.
	 */
	public static final int MOVED_TO_PAST = 126;

}
