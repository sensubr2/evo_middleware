
/**************************************************************************
 * Copyright (c) 2025 Synamedia and/or its affiliates.
 *
 * Synamedia PROPRIETARY and CONFIDENTIAL
 *
 * This software and all information contained herein is the exclusive property
 * of Synamedia and/or its affiliates. Unauthorized use, reproduction, or
 * distribution of this software, or any portion of it, is strictly prohibited
 * and may result in severe civil and criminal penalties, and will be prosecuted
 * to the maximum extent possible under the law.
 *
 * Project Name      : Synamedia Core EPG Engine
 * Module Name       : QR Code Signal Lock
 * File Name         : S23_T1_QRCode.java
 * Author            : vgokulms
 *
 **************************************************************************/

//[FEATURE_GENERIC_QR_CODE_SUPPORT_START]//

package com.nds.droid.app.testcases.QRCode;

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.SignalQualityExListener;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TransportStreamException;

import com.nds.core.util.QRCodeRequestProcessor;
import com.nds.core.util.QRCodeResponseListener;
import com.nds.core.util.QRCodeEvent;
import com.nds.core.util.QRCodeException;

/**
 * QR Code Signal Lock Test Case
 * 
 * Test Flow:
 * 1. Call TransportStreamManager to tune to Transport Stream
 * 2. Wait for signal lock notification via SignalLockStatusListener
 * 3. On signal lock notification, call ENGAPIRequestQRCode with required data (as passed by EPG)
 * 4. Wait for QRCode listener notification via QRCodeResponseListener
 * 5. If status is SUCCESS (0), verify Canvas is generated, mark test case as PASSED

 * 
 * QR Code Data Format (as passed by EPG):
 * ORB:<orbital>|LNB:<type>|UB:<userband>|TC:<tunercount>|T0:<status>|T1:<status>|...
 * 
 * @author vgokulms
 */
public class S23_T1_QRCode extends TestCase {

	private final String testCaseName = "S23_T1_QRCode";

	private TransportStreamManager tpStreamMgr = null;
	private TransportStream tpStream = null;
	private TransportStreamList tpStreamList = null;
	
	private QRCodeRequestProcessor qrCodeProcessor = null;
	private QRCodeResponseHandler qrResponseHandler = null;
	
	private SignalLockListener sigLockListener = null;
	private SignalQualityListener signalQualityListener = null;
	private int transportStreamIndex = 0;
	private int tunerID = TransportStreamManager.TUNER_1;  // TUNER_1 = 0 (Tuner ID 0)
	
	// Test state flags
	private boolean signalLocked = false;
	private boolean qrCodeRequested = false;
	private boolean monitoringActive = false;

	// Signal quality metrics
	private volatile int lastBitErrorRate = 0;
	private volatile int lastSignalStrength = 0;
	private volatile int lastSignalQuality = 0;
	private volatile int lastCarrierNoiseRatio = 0;
	private volatile boolean signalQualityReceived = false;
	/**
	 * Initialize test case
	 */
	public boolean init(String SequenceId, TestCaseParam tcp) {
		TestLog.info(testCaseName + " : Entering " + testCaseName + " :init");
		
		try {
			// Initialize transport stream manager
			tpStreamMgr = TransportStreamManager.getInstance();
			
			// Initialize QR code processor
			qrCodeProcessor = new QRCodeRequestProcessor();
			
			// Get tuner ID from parameters if available
			tunerID = TransportStreamManager.TUNER_1;
			TestLog.debug(testCaseName + " : Test case initialized successfully with Tuner ID: " + tunerID);
			
			return true;
			
		} catch (Exception e) {
			TestLog.debug("ERR: Failed to initialize test case: " + e.getMessage());
			e.printStackTrace();
			return false;
		}
	}

	/**
	 * Execute the QR code validation test
	 */
	public void execute() {
		TestLog.info(testCaseName + " : Executing " + testCaseName + " :  test");
		
		try {
			// Step 1: Get transport stream list
			tpStreamList = tpStreamMgr.getTransportStreamList();
			
			if (tpStreamList == null || tpStreamList.size() == 0) {
				TestLog.debug(testCaseName + " : ERR: Transport Stream List is empty");
				setResult(FAIL);
				return;
			}
			
			// Get default transport stream index
			transportStreamIndex = tpStreamMgr.getDefaultTransportStreamIndex((byte)tunerID);
			tpStreamList.setCurrentIndex(transportStreamIndex);
			
			tpStream = (TransportStream) tpStreamList.getCurrentElement();
			
			if (tpStream == null) {
				TestLog.debug(testCaseName + " : ERR: Failed to get Transport Stream");
				setResult(FAIL);
				return;
			}
			
			// Step 2: Register signal quality listener for BER and Signal Strength monitoring
			signalQualityListener = new SignalQualityListener();
			TestLog.debug(testCaseName + " : Registering signal quality listener for Tuner ID: " + tunerID);
			tpStreamMgr.registerSignalListener((byte)tunerID, signalQualityListener);

			// Step 3: Register signal lock listener and tune to transport stream
			sigLockListener = new SignalLockListener();
			TestLog.debug(testCaseName + " : Registering signal lock listener for Tuner ID: " + tunerID);
			tpStreamMgr.registerSignalListener((byte)tunerID, sigLockListener);
			
			TestLog.debug(testCaseName + " : Selecting Transport Stream for QR Code generation on Tuner ID: " + tunerID);
			tpStreamMgr.selectTransportStream((byte)tunerID, tpStream);
			
			// Wait for signal lock notification and QR code generation
			TestLog.debug(testCaseName + " : Waiting for signal lock notification...");
			stall(5000);
			
		} catch (IndexOutOfBoundsException e) {
			TestLog.debug(testCaseName + " : ERR: Index Out Of Bounds: " + e.getMessage());
			setResult(FAIL);
		} catch (NoSuchElementException e) {
			TestLog.debug(testCaseName + " : ERR: No Such Element: " + e.getMessage());
			setResult(FAIL);
		} catch (PersistentStoreException e) {
			TestLog.debug(testCaseName + " : ERR: Persistent Store Error: " + e.getMessage());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug(testCaseName + " : ERR: Invalid Parameter: " + e.getMessage());
			setResult(FAIL);
		} catch (TransportStreamException e) {
			TestLog.debug(testCaseName + " : ERR: Transport Stream Error: " + e.getMessage());
			setResult(FAIL);
		}
	}

	/**
	 * Build QR code data string as passed by EPG
	 * Format: ORB:<orbital>|LNB:<type>|UB:<userband>|TC:<tunercount>|T0:<status>|T1:<status>|
	 * Collects data directly from APIs and builds string
	 */
	private String buildQRCodeDataString() {
		StringBuffer sb = new StringBuffer();
		
		try {
			TestLog.debug(testCaseName + " : Building QR Code data string...");
			
			// Get delivery descriptor details
			int orbitalPos = 0;
			byte lnbChar = (byte)'U';
			String userBand = "00";

			TestLog.debug(testCaseName + " : Orbital Position: " + orbitalPos);
			TestLog.debug(testCaseName + " : LNB Type: " + (char)lnbChar);
			TestLog.debug(testCaseName + " : User Band: " + userBand);
			
			// Get tuner count and status
			int tunerCount = tpStreamMgr.getActiveNumOfLnbs();
			TestLog.debug(testCaseName + " : Active Tuner Count: " + tunerCount);
			
			// Build QR data string
			// Orbital position
			sb.append("ORB:");
			sb.append(String.valueOf(orbitalPos));
			sb.append("|");
			
			// LNB Type
			sb.append("LNB:");
			sb.append((char)lnbChar);
			sb.append("|");
			
			// User Band
			sb.append("UB:");
			sb.append(userBand);
			sb.append("|");
			
			// Tuner Count
			sb.append("TC:");
			sb.append(String.valueOf(tunerCount));
			sb.append("|");

			// BER
			sb.append("BER:");
			sb.append(String.valueOf(lastBitErrorRate));
			sb.append("|");

			// Signal Strength
			sb.append("SS:");
			sb.append(String.valueOf(lastSignalStrength));
			sb.append("|");

			// Signal Quality
			sb.append("SQ:");
			sb.append(String.valueOf(lastSignalQuality));
			sb.append("|");

			// Carrier-to-Noise Ratio
			sb.append("CNR:");
			sb.append(String.valueOf(lastCarrierNoiseRatio));
			sb.append("|");

			// Tuner Status
			for(int tunerIdx = 0; tunerIdx < tunerCount; tunerIdx++) {
				sb.append("T"+ tunerIdx + ":");
				if (signalLocked) {
					sb.append("1");  // Locked
				} else {
					sb.append("0");  // Not locked
				}
				sb.append("|");
			}

		} catch (Exception e) {
			TestLog.debug(testCaseName + " : ERR: Failed to build QR data string: " + e.getMessage());
			e.printStackTrace();
		}
		
		return sb.toString();
	}

	/**
	 * Call ENGAPIRequestQRCode with required data (as passed by EPG)
	 */
	private void requestQRCode() {
		try {
			if (qrCodeRequested) {
				TestLog.debug(testCaseName + " : QR Code already requested, skipping duplicate request");
				return;
			}
			
			TestLog.debug(testCaseName + " : Calling ENGAPIRequestQRCode...");
			
			// Build QR data string directly from current configuration
			String qrDataString = buildQRCodeDataString();
			TestLog.debug(testCaseName + " : QR Data String: " + qrDataString);
			
			// Create QR code response listener
			qrResponseHandler = new QRCodeResponseHandler();
			
			// Call requestQRCode API (requestType = QR_CODE_MW_REQ_TYPE_EPG_DATA, userData = qrDataString)
			qrCodeProcessor.requestQRCode(QRCodeRequestProcessor.QR_CODE_MW_REQ_TYPE_EPG_DATA, qrDataString, qrResponseHandler);
			qrCodeRequested = true;
			
			TestLog.debug(testCaseName + " : requestQRCode() called successfully, waiting for listener notification...");
			
		} catch (QRCodeException e) {
			TestLog.debug(testCaseName + " : ERR: QRCodeException in requestQRCode: " + e.getMessage());
			e.printStackTrace();
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug(testCaseName + " : ERR: Exception in requestQRCode: " + e.getMessage());
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	/**
	 * Cleanup resources
	 */
	public void unInit() {
		TestLog.info(testCaseName + " : Entering S23_T1_QRCode: unInit");
		
		// Stop signal quality monitoring if it was started (even if test failed or timed out)
		try {
			if (tpStreamMgr != null && monitoringActive) {
				TestLog.debug(testCaseName + " : Stopping signal quality extended monitoring for Tuner ID: " + tunerID);
				tpStreamMgr.stopSignalQualityExMonitoring((byte)tunerID);
				monitoringActive = false;
				TestLog.debug(testCaseName + " : Signal quality extended monitoring stopped successfully");
			}
		} catch (TransportStreamException e) {
			TestLog.debug(testCaseName + " : ERR: Failed to stop signal quality monitoring in cleanup: " + e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(testCaseName + " : ERR: Invalid parameter while stopping signal quality monitoring in cleanup: " + e.getMessage());
			e.printStackTrace();
		}

		try {
			// Deregister signal quality listener
			if (tpStreamMgr != null && signalQualityListener != null) {
				tpStreamMgr.deRegisterSignalListener((byte)tunerID, signalQualityListener);
			}

			// Deregister signal lock listener
			if (tpStreamMgr != null && sigLockListener != null) {
				tpStreamMgr.deRegisterSignalListener((byte)tunerID, sigLockListener);
			}
		} catch (InvalidParameterException e) {
			TestLog.debug(testCaseName + " : ERR: Failed to deregister listeners: " + e.getMessage());
			e.printStackTrace();
		}
		
		// No cleanup needed - QRCodeRequestProcessor manages listener lifecycle automatically
		
		// Clean up resources
		tpStreamMgr = null;
		tpStream = null;
		tpStreamList = null;
		
		qrCodeProcessor = null;
		qrResponseHandler = null;
		
		sigLockListener = null;
		signalQualityListener = null;
	}

	/**
	 * Signal lock status listener
	 * Wait for signal lock notification, then start signal quality monitoring
	 * The signal quality callback will handle QR code request
	 */
	private class SignalLockListener implements SignalLockStatusListener {
		public void signalLockStatus(int tunerID, int lockStatus) {
			TestLog.debug(testCaseName + " : Signal lock status callback for Tuner " + tunerID + ": " + lockStatus);
			
			if (lockStatus == TunerStatus.NOT_LOCKED) {
				TestLog.debug(testCaseName + " : Signal is Not locked - proceeding with QR code generation anyway");
				signalLocked = false;

				// Even without signal lock, generate QR code with available data
				requestQRCode();

			} else if (lockStatus == TunerStatus.LOCKED) {
				TestLog.debug(testCaseName + " : Signal is LOCKED");
				signalLocked = true;

				// Start signal quality monitoring to collect BER, Signal Strength, etc.
				try {
					TestLog.debug(testCaseName + " : Starting signal quality extended monitoring for Tuner ID: " + tunerID);
					tpStreamMgr.startSignalQualityExMonitoring((byte)tunerID);
					monitoringActive = true;
					TestLog.debug(testCaseName + " : Signal quality extended monitoring started successfully");
					TestLog.debug(testCaseName + " : Waiting for signal quality callback to collect data and request QR code...");

				} catch (TransportStreamException e) {
					TestLog.debug(testCaseName + " : ERR: Failed to start signal quality monitoring: " + e.getMessage());
					e.printStackTrace();
				} catch (InvalidParameterException e) {
					TestLog.debug(testCaseName + " : ERR: Invalid parameter for signal quality monitoring: " + e.getMessage());
					e.printStackTrace();
				}
			} else {
				TestLog.debug(testCaseName + " : Unknown signal status: " + lockStatus);
			}
		}
	}

	/**
	 * Signal Quality Extended Listener
	 * Collect BER, Signal Strength, Signal Quality, and Carrier-to-Noise Ratio
	 * Only process the FIRST callback to avoid multiple QR code requests
	 */
	private class SignalQualityListener implements SignalQualityExListener {
		public void signalQualityEx(int tunerID, int bitErrorRate, int signalStrength, 
									int signalQuality, int carrierNoiseRatio, int transportStreamId) {

			// Process only the first callback
			if (signalQualityReceived) {
				TestLog.debug(testCaseName + " : Signal quality already received, ignoring duplicate callback");
				return;
			}

			TestLog.info(testCaseName + " : *** Signal quality Ex event received for Tuner " + tunerID + " ***");
			TestLog.info(testCaseName + " : Bit Error Rate: " + bitErrorRate);
			TestLog.info(testCaseName + " : Signal Strength: " + signalStrength);
			TestLog.info(testCaseName + " : Signal Quality: " + signalQuality);
			TestLog.info(testCaseName + " : Carrier-to-Noise Ratio: " + carrierNoiseRatio);
			TestLog.info(testCaseName + " : Transport Stream ID: " + transportStreamId);

			// Store the latest signal quality metrics
			lastBitErrorRate = bitErrorRate;
			lastSignalStrength = signalStrength;
			lastSignalQuality = signalQuality;
			lastCarrierNoiseRatio = carrierNoiseRatio;
			signalQualityReceived = true;  // Mark as received to prevent processing more callbacks

			// Stop monitoring immediately to prevent continuous callbacks
			try {
				TestLog.debug(testCaseName + " : Stopping signal quality extended monitoring for Tuner ID: " + tunerID);
				tpStreamMgr.stopSignalQualityExMonitoring((byte)tunerID);
				monitoringActive = false;
				TestLog.debug(testCaseName + " : Signal quality extended monitoring stopped successfully");
			} catch (TransportStreamException e) {
				TestLog.debug(testCaseName + " : ERR: Failed to stop signal quality monitoring: " + e.getMessage());
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				TestLog.debug(testCaseName + " : ERR: Invalid parameter for stopping signal quality monitoring: " + e.getMessage());
				e.printStackTrace();
			}

			// Now request QR code with the collected signal quality data
			requestQRCode();
		}
	}

	/**
	 * QR Code Response Handler
	 * Wait for QR code listener notification, check if status is SUCCESS and validate canvas
	 */
	private class QRCodeResponseHandler implements QRCodeResponseListener {
		public void onQRCodeResponse(QRCodeEvent event) {
			TestLog.debug(testCaseName + " : QR Code listener notification received");
			
			if (event == null) {
				TestLog.debug(testCaseName + " : ERR: QR Code event is null");
				setResult(FAIL);
				return;
			}
			
			byte status = event.getStatus();
			TestLog.debug(testCaseName + " : QR Code response status: " + status);
			
			if (status == QRCodeEvent.SUCCESS) {
				TestLog.debug(testCaseName + " : QR Code generation SUCCESS status received");
				
				// Validate canvas to ensure QR code was actually generated
				// Canvas is only populated when natGetNativeCanvasReference() returns JNI.OK
				try {
					com.nds.core.daVinci.Canvas canvas = event.getCanvas();
					
					if (canvas == null) {
						TestLog.debug(testCaseName + " : ERR: Canvas is null - natGetNativeCanvasReference() did NOT return JNI.OK");
						TestLog.debug(testCaseName + " : ERR: QR code generation failed at native layer");
						setResult(FAIL);
						return;
					}

					TestLog.debug(testCaseName + " : SUCCESS: Canvas retrieved");
					
					// Validate canvas dimensions
					int width = canvas.getAbsoluteWidth();
					int height = canvas.getAbsoluteHeight();
					TestLog.debug(testCaseName + " : Canvas dimensions: " + width + "x" + height);
					
					if (width <= 0 || height <= 0) {
						TestLog.debug(testCaseName + " : ERR: Invalid canvas dimensions: " + width + "x" + height);
						setResult(FAIL);
						return;
					}
					
					TestLog.debug(testCaseName + " : SUCCESS: Canvas has valid dimensions - QR code generated successfully");
					setResult(PASS);
					
				} catch (QRCodeException e) {
					TestLog.debug(testCaseName + " : ERR: QRCodeException while validating canvas: " + e.getMessage());
					e.printStackTrace();
					setResult(FAIL);
				} catch (Exception e) {
					TestLog.debug(testCaseName + " : ERR: Exception while validating canvas: " + e.getMessage());
					e.printStackTrace();
					setResult(FAIL);
				}
			} else {
				TestLog.debug(testCaseName + " : ERR: QR Code generation FAILED with status: " + status);
				setResult(FAIL);
			}
		}
	}

}
//[FEATURE_GENERIC_QR_CODE_SUPPORT_END]//
