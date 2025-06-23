/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  GPRS Support on STB
 *  Task/Module Name    :  com.nds.epg.gprs
 *  File Name           :  GPRSDiagnostics.java
 *  Author              :  
 *  Originated          :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
package com.nds.epg.gprs;

/**
 * The <code>GPRSDiagnostics</code> interface provides Application to get the
 * GPRS Module diagnostics information.
 */
public interface GPRSDiagnostics {

	/**
	 * Method to get the IMEI Number
	 * 
	 * @return imeiNumber
	 */
	public int getIMEINumber();

	/**
	 * Method to get the GPRS Software Version
	 * 
	 * @return gprsSWversion
	 */
	public int getGPRSSWVersion();

	/**
	 * Method to get the GPRS Module Status.Whether the GPRS is Active or
	 * Inactive.<br>
	 * This is Synchronous API expose to EPG to get the GPRS Device Status at
	 * any point of time.
	 * 
	 * @return gprsModuleStatus<br> {@link GPRSStatusEvent#GPRS_STATUS_ACTIVE}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_BAD_SIGNATURE}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_GSMID_MISMATCH}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_INACTIVE}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_NO_RESPONSE_IN_K_SECONDS}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_NO_SYNC_WORD_RSP}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_EMPTY}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_MISMATCH}<br>
	 *         {@link GPRSStatusEvent#GPRS_STATUS_STATION_LIST_MISMATCH}<br>
	 */
	public int getGPRSModuleStatus();
}
