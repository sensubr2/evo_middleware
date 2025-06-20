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
 *  Task/Module Name    :  com.nds.core.epg.diagnostics
 *  File Name           :  SoftwareDownloadDiagnosticsImpl.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DownloadError;
import com.nds.epg.diagnostics.SoftwareDownloadDiagnostics;
import com.nds.epg.diagnostics.DiagnosticsException;

/**
 * The implementaiton <code>SoftwareDownloadDiagnostics</code> interface
 * provides methods to get all the diagnostics information related to software
 * download.
 */

public final class SoftwareDownloadDiagnosticsImpl implements
		SoftwareDownloadDiagnostics {

	/**
	 * Download Error information
	 */
	private DownloadError Error;

	/**
	 * start time of download int utc form
	 */
	private long startTime;

	/**
	 * end time of download int utc form
	 */
	private long endTime;

	/**
	 * Status of download
	 */
	private int downloadStatus;

	/**
	 * Percentage of download completed.
	 */
	private int percentageCompleted;

	/**
	 * New version of the software.
	 */
	private int newVersion;

	/**
	 * Native method that gets the <code>DownloadDiagnostics</code> related
	 * information
	 *
	 * @param data
	 *            an instance of the <code>SoftwareDownloadDiagnostics</code>
	 * @return status code of the native methods execution
	 */
	private static native int natGetSoftwareDownloadDiagnostics(
			SoftwareDownloadDiagnosticsImpl data, byte downloadSoftwareID);

	/**
	 * Creates an instance of the SoftwareDownloadDiagnostics
	 */
	public SoftwareDownloadDiagnosticsImpl() {
		Error = new DownloadError();
		natGetSoftwareDownloadDiagnostics(this, MRS_ID);
	}

	/**
	 * Creates an instance of the SoftwareDownloadDiagnostics.
	 * This instance contains information of MRS(Main Receiver software) or
	 * BL(NDS Boot loader 2)depending the input parameter downloadSoftwareID
	 */
	public SoftwareDownloadDiagnosticsImpl(final byte downloadSoftwareID) throws DiagnosticsException {
		if ((downloadSoftwareID < SoftwareDownloadDiagnostics.MRS_ID) ||
			(downloadSoftwareID > SoftwareDownloadDiagnostics.BL_ID)){
			throw new IllegalArgumentException();
		}
		Error = new DownloadError();
		if (natGetSoftwareDownloadDiagnostics(this, downloadSoftwareID) == JNI.ERROR){
			throw new DiagnosticsException(0);
		}
	}

	/**
	 * Get the current status of download e.g. idle, running, aborted and others
	 *
	 * @see com.nds.epg.diagnostics.SoftwareDownloadDiagnostics#getDownloadStatus()
	 */
	public int getDownloadStatus() {
		return downloadStatus;
	}

	/**
	 * Get the percentage of download completed.
	 *
	 * @see com.nds.epg.diagnostics.SoftwareDownloadDiagnostics#getPercentageCompeted()
	 */
	public int getPercentageCompeted() {
		return percentageCompleted;

	}

	/**
	 * Get the start time of download.
	 *
	 * @see com.nds.epg.diagnostics.SoftwareDownloadDiagnostics#getStartTime()
	 */
	public long getStartTime() {
		return startTime;
	}

	/**
	 * Get the end time of download.
	 *
	 * @see com.nds.epg.diagnostics.SoftwareDownloadDiagnostics#getEndTime()
	 */
	public long getEndTime() {
		return endTime;
	}

	/**
	 * Get the error encountered during download
	 *
	 * @return <code>DownloadError</code>
	 */
	public DownloadError getDownloadError() {
		return Error;
	}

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
	public int getNewSoftwareVersion() {
		return newVersion;
	}
}