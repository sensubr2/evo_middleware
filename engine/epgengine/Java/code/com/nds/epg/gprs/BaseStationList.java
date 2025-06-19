/* ****************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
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
 *  File Name           :  BaseStationList.java
 *  Author              :  
 *  Originated          :
 *  Description         :  Interface for Base Station List
 ******************************************************************************/
package com.nds.epg.gprs;

import com.nds.core.util.List;

/**
 * <code>BaseStationList</code> interface provides a list of informations for
 * all the scanned base station.<br>
 * See {@link GPRSManager#getBaseSationList()}
 * <p>
 * Provide the Application to commit the Station list<br>
 * {@link BaseStationList#commitBaseStationList()}.
 */
public interface BaseStationList extends List {

	/**
	 * Method to commit the Base Station List <br>
	 * EPG should call this API to commit the Base Station List<br>
	 * No need of passing the Committed Base Station Info.Core will be Caching
	 * it on every Scan
	 * 
	 * @return Status {@link JNI#OK} - If the commit API Call is success. <br>
	 *         {@link GPRSException#COMMIT_FAILED_SCAN_NOT_SUCCESSFUL} - If the
	 *         Commit is called by Application, but Scan is not successfully
	 *         Completed.<br> {@link GPRSException#OPERATION_FAILED} - If the Commit
	 *         API call Fails.
	 */
	public abstract void commitBaseStationList() throws GPRSException;
}