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
 *  File Name           :  CNRInfo.java                              		   *
 *  Author              :  Sandesh Mainkar                              	   *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :  Provides information on the CNR values for the 	   *
 *                         target                                              *
 ******************************************************************************/

package com.nds.epg.system;

/**
 * <code> CNRInfo </code> Interface to retrieve the CNR values defined 
 * for the target {@link ClientProfile}.
 * <p>
 * This interface provides methods to get the information of the CNR values
 * </p>
 */
public interface CNRInfo {

	/**
	 * To retrieve the CNR Threshold value.
	 *
	 * @return - Threshold value for CNR.
	 *
	 */
	int getCNRThresholdValue();

	/**
	 * To retrieve CNR Monitor Timeout value.
	 *
	 * @return - CNR Monitor Timeout value.
	 *
	 */
	int getCNRMonitorTimeoutValue();
	
	/**
	 * To retrieve the CNR Max value.
	 *
	 * @return - Maximum CNR value.
	 *
	 */
	int getCNRMaxValue();
	
	/**
	 * To retrieve the CNR Min value.
	 *
	 * @return - Minimum CNR value.
	 *
	 */
	int getCNRMinValue();
	
}
