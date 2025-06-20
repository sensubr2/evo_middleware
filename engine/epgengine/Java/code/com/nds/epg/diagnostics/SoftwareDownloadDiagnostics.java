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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  SoftwareDownloadDiagnostics.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

/**
 * The <code>SoftwareDownloadDiagnostics</code> interface provides the
 * diagnostics information related to software download. This information
 * includes the status of the software download, the percentage of download,
 * start and end time of download and the download errors if any.
 */

public interface SoftwareDownloadDiagnostics {

	/** Main Receiver software ID */
    public static final byte MRS_ID = 0 /*1*/;

 

    /** Boot loader 2 ID */
    public static final byte BL_ID = 1  /*2*/;

 

    /** BL2 Configurator ID */
    public static final byte BL2CFG_ID = 2;

 

    /** Boot loader 3 ID */
    public static final byte BL3_ID = 3;

	/**
	 * Get the current status of download e.g. idle, running, aborted and others
	 * @see com.nds.epg.diagnostics.DownloadStatus
	 * @return current download status
	 */
	public int getDownloadStatus();

	/**
	 * Get the percentage of download completed.
	 *
	 * @return percentage of download completed.
	 */
	public int getPercentageCompeted();

	/**
	 * Get the start time of download int UTC form. Application can use this
	 * return value(long) to convert it to a user understandable format.
	 *
	 * @return start time of download int UTC form
	 */
	public long getStartTime();

	/**
	 * Get the end time of download int UTC form. Application can use this
	 * return value(long) to convert it to a user understandable format.
	 *
	 * @return end time of download int UTC form
	 */
	public long getEndTime();

	/**
	 * Get the error encountered if any in the software download
	 *
	 * @return <code>DownloadError</code> object that contains the error
	 *         level, error number and error type
	 */
	public DownloadError getDownloadError();

	/**
	* Get new Software Version. 
	* 
	* <p>
	* This method will return data only when a new Software is available and
	* waiting for it to be applied.
	* </p>
	*
	* @return new IRD version.
	*/
	public int getNewSoftwareVersion();
}