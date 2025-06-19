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
 *  File Name           :  ABRStreamingDiagnostics.java	   		       			*
 *  Author              :  Surendra Singh                              	        *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  ABRStreamingDiagnostics Interface					*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *																				*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.diagnostics;

/**
 * <p>
 * <code>ABRStreamingDiagnostics</code> Interface provides information related
 * to ABR(Adaptive BitRate) Streaming.
 * </p>
 */
public interface ABRStreamingDiagnostics {

	/**
	 * Method to get Current Average Streaming BitRate.
	 * 
	 * @return BitRates in KBPS.
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 */
	long getCurrentStreamingRate() throws DiagnosticsException;

	/**
	 * Method to get Current decoded chunk BitRate.
	 * 
	 * @return BitRates in KBPS.
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 */
	long getCurrentDecodedChunkBitRate() throws DiagnosticsException;

	/**
	 * Method to get Current Downloading chunk BitRate.
	 * 
	 * @return BitRates in KBPS.
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 */
	long getCurrentDownloadingChunkBitRate() throws DiagnosticsException;

	/**
	 * Method to get Current decoded chunk Number.
	 * 
	 * @return chunk number.
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 */
	long getCurrentDecodedChunkNumber() throws DiagnosticsException;

	/**
	 * Method to get number of available BitRates.as currently tuned IP service
	 * can have multiple BitRate chunks.
	 * 
	 * @return number of available BitRates.
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 */
	long getNumberOfAvailableBitRate() throws DiagnosticsException;

	/**
	 * Method to get last Downloaded chunk Number.
	 * 
	 * @return chunk number
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed.
	 */
	long getLastDownloadedChunkNumber() throws DiagnosticsException;

	/**
	 * Method to get last Downloaded chunk size
	 * 
	 * @return chunk size in bytes
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed
	 */
	long getLastDownloadedChunkSize() throws DiagnosticsException;

	/**
	 * Method to get current Decoded Chunk size
	 * 
	 * @return chunk size in bytes
	 * 
	 * @throws DiagnosticsException
	 *             DiagnosticsException will be thrown if the operation is
	 *             failed
	 */
	long getCurrentDecodedChunkSize() throws DiagnosticsException;
}
