/* ******************************************************************************
 *           Copyright (c) 2018       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.syshistory								*
 *  File Name           :  SysHistoryManager.java    			   						    *
 *  Author              :  uvaraja pandian                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager class for the sys history 	          	    *
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.system.syshistory;

import com.nds.core.epg.system.syshistory.SysHistoryManagerImpl;

/**
 * <p>
 * SysHistory component is used to log the history of the STB system in the configured device ex.ffs, harddisk etc.
 * </p>
 *
 * <strong>Code Snippet and the sequence of call flows:</strong><br>
 *
 * <pre>
 * Application can get the <code>SysHistoryManager</code> via
 * {@link SysHistoryManager#getInstance()}
 *
 * 1. Sample code flow for logging the SysHistory details
 *
 * Application can get SysHistoryWriter via
 * {@link #createWriter(String)} and set the
 * request.
 *
 * SysHistoryManager manager = SysHistoryManager.getInstance();
 * SysHistoryWriter record = manager.createWriter("RF4CEOTA");
 *
 * record.setSeverity(SysHistoryManager.RECORD_SEVERITY_TYPE_INFO);
 * record.setText("Version: 68.7.11");
 *
 * // Application could record the text for showing the history.
 * record.writeRecord();
 *
 * *************************************************************************
 *
 * 2. Sample code flow for reading the SysHistory details
 *
 * Application can get SysHistoryReader via
 * {@link #createReader(String)} and set the
 * request.
 *
 * SysHistoryManager manager = SysHistoryManager.getInstance();
 * SysHistoryReader readerObj = manager.createReader("RF4CEOTA")
 * Record record[] = null;
 * SysHistoryFilter filterObj = readerObj.getFilter();
 * filterObj.setBaseSeverity(SysHistoryManager#RECORD_SEVERITY_TYPE_INFO)
 *
 * readerObj.setPosition(SysHistoryManager.RECORD_FETCH_POSITION_BEGIN);
 * readerObj.setDirection(SysHistoryManager.RECORD_FETCH_DIRECTION_NEXT);
 * readerObj.setFilter(filterObj);
 * records = readerObj.fetchRecord(2);
 *
 * readerObj.close(); //must be called to release any cached instance stored by the MW
 * </pre>
 */
public abstract class SysHistoryManager {
	/**
	 * An instance of the SysHistoryManager Manager
	 */
	private static SysHistoryManager _Instance;

	/**
	* API status Success
	*/
	public static final int API_STATUS_SUCCESS = 0;

	/**
	* API status Discontinuity
	*/
	public static final int API_STATUS_DISCONTINUITY = 1;

	/**
	 * Record Severity type None
	 */
	public static final int RECORD_SEVERITY_TYPE_NONE = 0;

	/**
	 * Record Severity type info
	 */
	public static final int RECORD_SEVERITY_TYPE_INFO = 1;

	/**
	 * Record Severity type debug
	 */
	public static final int RECORD_SEVERITY_TYPE_DEBUG = 2;

	/**
	 * Record Severity type warning
	 */
	public static final int RECORD_SEVERITY_TYPE_WARNING = 3;

	/**
	 * Record Severity type error
	 */
	public static final int RECORD_SEVERITY_TYPE_ERROR = 4;

	/**
	 * Record Severity type critical
	 */
	public static final int RECORD_SEVERITY_TYPE_CRITICAL = 5;

	/**
	 * Fetch Position from the beginning of the file
	 */
	public static final int RECORD_FETCH_POSITION_BEGIN = 0;

	/**
	 * Fetch Position from end of the file
	 */
	public static final int RECORD_FETCH_POSITION_END = 1;

	/**
	 * Fetch Position from current pointer of the file
	 */
	public static final int RECORD_FETCH_POSITION_CURRENT = 2;

	/**
	 * Fetch direction backward
	 */
	public static final int RECORD_FETCH_DIRECTION_PREVIOUS = 0;

	/**
	 * Fetch direction forward
	 */
	public static final int RECORD_FETCH_DIRECTION_NEXT = 1;
	/**
	 * Protected constructor for singleton class
	 */
	protected SysHistoryManager() {
		/* Default constructor */
	}

	/**
	 * Singleton access to the <code>SysHistoryManager</code> implementation.
	 *
	 * @return the <code>SysHistoryManager</code> instance.
	 */
	public static SysHistoryManager getInstance() {
		if (_Instance == null) {
			_Instance = new SysHistoryManagerImpl();
		}

		return (_Instance);
	}

	/**
	 * Method to create the reader for the component/client name.
	 *
	 * @param clientName
	 *            Client/component name
	 *
	 * @return {@link SysHistoryReader}
	 *
	 * @throws IllegalArgumentException
	 *             when clientName is null.
	 *
	 * @throws SysHistoryException
	 *             {@link SysHistoryException#NOT_OK}
	 * close should be called to release the created instance else it will fail to fetch the next records
	 */
	public abstract SysHistoryReader createReader(String clientName) throws SysHistoryException;

	/**
	 * Method to create the writer for the component/client name.
	 *
	 * @param clientName
	 *            Client/component name
	 *
	 * @return {@link SysHistoryWriter}
	 *
	 * @throws IllegalArgumentException
	 *             when clientName is null.
	 *
	 * @throws SysHistoryException
	 *             {@link SysHistoryException#NOT_OK}
	 */
	public abstract SysHistoryWriter createWriter(String clientName) throws SysHistoryException;
}
