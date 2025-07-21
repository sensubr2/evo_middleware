/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name           			: NDS  Core Engine DROID
 *  Task/Module Name   				: XTVLivePause
 *  File Name               		: XTVLivePauseTestcase1 
 *  Author                  		: vinayvi
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.XTVLivePause;

import java.util.NoSuchElementException;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.media.Stream;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.InvalidEventException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.*;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/* Test case description: Live Pause and Catch upto Live
 * STEPS  --> 
 * Tune to a channel
 * Pause
 * Catch up to live
 * */

public class XTVLivePauseTestcase1 extends TestCase implements
		StreamStateListener {
	RecordHelper recordHelper = null;
	int indexOfService;
	ServiceList serList = null;
	Stream stream = null;
	TestCaseParam tcp = null;
	StreamManager streamManager = null;
	private PVRControl pvrControl;
	boolean isOperationSucess = true;
	boolean isTestCasePass = false;
	boolean livestarted = false;
	int count = 0;
	private Service service = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[XTVLivePauseTestcase1][Init] called");
		this.tcp = param;
		streamManager = StreamManager.getInstance();
		try {
			pvrControl = SystemManager.getInstance().getXTVControl();
			streamManager = StreamManager.getInstance();
			recordHelper = new RecordHelper();
			recordHelper.deleteAllRecords();
			// set RB depth == 0
			pvrControl.setRBDuration(0, true);
			SystemManager.getInstance().setXTVControl(pvrControl);
			ServiceSelector serSel = new ServiceSelector();
			serList = serSel.getServiceList();

			try {
				streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
				TestLog.info("Registered STREAM_STATE_LISTENER");
			} catch (InvalidParameterException e1) {
				TestLog.info("[XTVLivePauseTestcase1][init()]"
						+ "caught InvalidParameterException " + e1.getMessageId() + e1.getMessage());
				e1.printStackTrace();
			}
			TestLog.info("serviceList size is : " + serList.size());

			indexOfService = serList.findService(ParameterExtractor
					.getIntParamValue(tcp, "Service1"));
			service = (Service) serList.elementAt(indexOfService);
			serSel.tuneToChannel(ParameterExtractor // Tune to a channel, Goes
													// to StreamStateChanged for
													// LIVE
					.getIntParamValue(tcp, "Service1"));
			int channelNumber = serSel.getCurrentChannelNumber();
			TestLog.info("The tuned service is " + channelNumber);

			/* Max wait time for notification */
			stall(80000);

		}

		catch (NoSuchElementException e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught NoSuchElementException "
					+ e.getMessage());
			isOperationSucess = false;
		}

		catch (ServiceNotFoundException e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught ServiceNotFoundException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (StreamException e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught StreamException "
					+ e.getMessageId());
			isOperationSucess = false;
		} catch (FeatureNotSupportedException e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught FeatureNotSupportedException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (InvalidParameterException e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught InvalidParameterException "
					+ e.getMessage() + e.getMessageId());
			isOperationSucess = false;
		} catch (PersistentStoreException e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught  PersistentStoreException "
					+ e.getMessage());
			isOperationSucess = false;
		} catch (Exception e) {
			TestLog.info("[XTVLivePauseTestcase1][Init] caught   exception"
					+ e.getMessage());
			isOperationSucess = false;
			e.printStackTrace();
		}

		if (isOperationSucess)
			return true;
		else
			return false;

	}

	public void execute() {
		TestLog.info("[XTVLivePauseTestcase1][Execute] called");

		if (livestarted) {
			TestLog.info("live started");
			try {

				streamManager.getStream().setSpeed(0); // Pause, Goes to streamStateChanged
				stall(EventListHelper.WAIT_FOR_CHANGE);
				TestLog.info("The live viewing Stream Has been paused");
				TestLog.info("Live pause Waiting");

			} catch (InvalidParameterException e) {
				TestLog.info("[XTVLivePauseTestcase1][Execute()]exception caught InvalidParameterException"
						+ e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				TestLog.info("[XTVLivePauseTestcase1][Execute()] exception caught"
						+ "StreamException " + e.getMessageId());

				e.printStackTrace();
			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase1][Execute()] exception");
				e.printStackTrace();

			}
		}

	}

	public void unInit() {
		TestLog.info("[XTVLivePauseTestcase1][unInit()]");
		if (isTestCasePass) {
			setResult(PASS);
			TestLog.info("The result has been set to PASS");
		} else {
			setResult(FAIL);
			TestLog.info("The result has been set to FAIL");
		}

		if (getResult() == 0) {
			try {
				StreamManager.getInstance().deRegisterListener(
						STREAM_STATE_LISTENER, this);
				TestLog.info("DeRegistered STREAM_STATE_LISTENER");
				StreamManager.getInstance().deRegisterListener(
						STREAM_SPEED_LISTENER, this);
				TestLog.info("DeRegistered STREAM_SPEED_LISTENER");
			} catch (InvalidParameterException e) {

				e.printStackTrace();
			}

		}

	}

	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);
		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.LIVE)) {

			count = count + 1; // Initially count is set to 0, here count=1
			TestLog.info("[XTVLivePauseTestcase1][streamStateChanged] Count----->"
					+ count);
			if (count == 1) {
				livestarted = true;
				TestLog.info("[XTVLivePauseTestcase1][streamStateChanged] Live Started ----- >"
						+ livestarted); // Goes to execute block
			}

			else {
				TestLog.info("[XTVLivePauseTestcase1][streamStateChanged]"
						+ "The stream has been changed to live");

				isTestCasePass = true; // Comes here after catch up to live and test case
								// passes

			}
		}

		if ((newState == StreamStateListener.STREAM_STARTED)
				&& (streamType == StreamType.RB_PLAYBACK)) {
			try {

				streamManager.getStream().catchLive(); // Catch up to live
				stall(40000);
				TestLog.info("[XTVLivePauseTestcase1][streamStateChanged] Catch upto live on stream called");

			} catch (Exception e) {
				TestLog.info("[XTVLivePauseTestcase1][streamStateChanged]"
						+ "exception caught");
				e.printStackTrace();
			}

		}

	}

}
