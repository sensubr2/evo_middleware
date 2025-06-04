/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  DROID
 *  File Name           	:  TimerManager
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import java.util.Timer;
import java.util.TimerTask;

import com.nds.epg.appbase.InvalidParameterException;

public class TimerManager {

	private static TimerManager currentInstance;

	private Timer timerInstance;

	private TimerListener objectToBeNotified;

	private LocalTimerTask timerTask;

	public static TimerManager getInstace() {

		if (currentInstance == null) {
			currentInstance = new TimerManager();
		}
		return currentInstance;
	}

	/**
	 * Register a listener to be notified after the wait time out
	 * 
	 * @param timerListener
	 *            Listener object to be notified
	 * @throws InvalidParameterException
	 *             if the listener passed is NULL
	 */
	public void registerTimerListener(TimerListener timerListener)
			throws InvalidParameterException {

		if (timerListener != null) {
			objectToBeNotified = timerListener;
		} else {
			throw new InvalidParameterException(0,
					"Listener object cannot be null");
		}
	}

	/**
	 * Notifies the registered listener after the wait time
	 * 
	 * Please use the stall(wait) before the using this wait where wait >
	 * waitInMiliSeconds used in this wait(waitInMiliSeconds)
	 * 
	 * @param waitInMiliSeconds
	 */
	public void setWaitTime(int waitInMiliSeconds) {

		if (timerInstance != null) {
			timerInstance.cancel();
			timerInstance = null;
		}

		timerInstance = new Timer();

		if (timerTask != null) {
			timerTask.cancel();
			timerTask = null;
		}

		timerTask = new LocalTimerTask();
		timerInstance.schedule(timerTask, waitInMiliSeconds);

	}

	public void deRegisterTimerListener(TimerListener timerListener) {
		objectToBeNotified = null;
	}

	private class LocalTimerTask extends TimerTask {

		public void run() {
			if (objectToBeNotified != null) {
				objectToBeNotified.waitTimeComplete();
			}
		}
	}

}
