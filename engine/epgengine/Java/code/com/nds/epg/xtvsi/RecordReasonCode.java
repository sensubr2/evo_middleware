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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.xtvsi									*
 *  File Name           :  RecordInterruptedReason.java 						*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with Xtv SI module		          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Aug 11 2006 16:28:56  $ 	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.xtvsi;
import com.nds.core.iXTV.xtvsi.IRecordReasonCode;

/**
 * <code>RecordReasonCode</code>Interface Provides the values of the
 * Recording Failed reason. This is used to know the reason when the XtvEvent
 * status is partial recording or Failed recording.
 */

public interface RecordReasonCode extends IRecordReasonCode{

	/**
	 * The recording is failed because the event was moved past to the current time.
	 */
	public static final int MOVED_TO_PAST = 126;

}
