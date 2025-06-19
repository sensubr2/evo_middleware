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
 *  Project Name        :  EPG engine                                         	*
 *  Task/Module Name    :  com.nds.epg.diagnostics                 				*
 *  File Name           :  ABRStreamingDiagnosticsImpl.java	   		    		*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  ABRStreamingDiagnosticsImpl class					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.JNI;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.ABRStreamingDiagnostics;

public class ABRStreamingDiagnosticsImpl implements ABRStreamingDiagnostics {
	private long currentStreamingRate;

	private long currentDecodedChunkBitRate;

	private long currentDecodedChunkNumber;

	private long currentDownloadingChunkBitRate;

	private long numberOfAvailableBitRate;

	private long lastDownloadedChunkNumber;

	private long lastDownloadedChunkSize;

	private long currentDecodedChunkSize;

	private int status;

	public ABRStreamingDiagnosticsImpl() {

		natGetABRStreamingDiagnostics();
	}

	public long getCurrentStreamingRate() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.currentStreamingRate;
	}

	public long getCurrentDecodedChunkBitRate() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.currentDecodedChunkBitRate;

	}

	public long getCurrentDecodedChunkNumber() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.currentDecodedChunkNumber;
	}

	public long getCurrentDownloadingChunkBitRate() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.currentDownloadingChunkBitRate;
	}

	public long getNumberOfAvailableBitRate() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.numberOfAvailableBitRate;
	}

	public long getLastDownloadedChunkNumber() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.lastDownloadedChunkNumber;
	}

	public long getLastDownloadedChunkSize() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.lastDownloadedChunkSize;
	}

	public long getCurrentDecodedChunkSize() throws DiagnosticsException {
		if (status != JNI.OK) {
			throw new DiagnosticsException(
					DiagnosticsException.OPERATION_FAILED);
		}
		return this.currentDecodedChunkSize;
	}

	private native void natGetABRStreamingDiagnostics();
}
