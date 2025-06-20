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
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.cam									*
 *  File Name           :  CAMManagerImpl.java     								*
 *  Author              :  Latish Gianchandani									*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager for CAM Module			          			*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.1  $$Author:   santoshk  $$Date:   Feb 03 2007 02:13:40  $ 	*
 *                                                                             	*
 ****************************************************************************** */
//[FEATURE_CAM_START]//

package com.nds.core.epg.videoguard.cam;

import java.util.Vector;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.videoguard.cam.CAMException;
import com.nds.epg.videoguard.cam.CAMInfo;
import com.nds.epg.videoguard.cam.CAMList;
import com.nds.epg.videoguard.cam.CAMManager;
import com.nds.epg.videoguard.cam.CAMMsg;
import com.nds.epg.videoguard.cam.CAMMsgListener;
import com.nds.epg.videoguard.cam.CAMStatusListener;

public class CAMManagerImpl extends CAMManager {

	/**
	 * Handler for CAM message events.
	 */
	private CAMMsgHandler camMsgHandler = null;

	/**
	 * Handler for CAM status events.
	 */
	private CAMStatusHandler camStatusHandler = null;

	/**
	 * private internal class for CAM message events.
	 */
	private class CAMMsgHandler {

		/**
		 * Vector for CAM Messages listener.
		 */
		private Vector notifyCAMMsgListenerList = null;

		/* call back method for the native layer */
		public void event(int msgID, int msgType, int menuSize) {

			CAMMsg message = null;
			switch (msgType) {
			case CAMMsg.MESSAGE_TYPE_ENQUIRY:
				try {
					message = new CAMMsgEnquiryImpl(msgID, msgType);
				} catch (InvalidParameterException e) {
					message = null;
				} catch (CAMException e) {
					message = null;
				}
				break;
			case CAMMsg.MESSAGE_TYPE_LIST:
			case CAMMsg.MESSAGE_TYPE_MENU:
				try {
					message = new CAMMsgMenuImpl(msgID, msgType, menuSize);
				} catch (InvalidParameterException e) {
					message = null;
				} catch (CAMException e) {
					message = null;
				}
				break;
			case CAMMsg.MESSAGE_TYPE_REMOVE:
				try {
					message = new CAMMsgImpl(msgID, msgType);
				} catch (InvalidParameterException e) {
					message = null;
				}
				break;
			default:
				break;
			}

			if (message != null) {
				for (int i = 0; i < notifyCAMMsgListenerList.size(); i++) {
					((CAMMsgListener) notifyCAMMsgListenerList.elementAt(i))
							.notifyCAMMsg(message);
				}
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public CAMMsgHandler() {
			notifyCAMMsgListenerList = new Vector(0, 5);
		}

		private boolean isAlreadyRegistered(CAMMsgListener appListener) {
			boolean alreadyRegisterd = false;
			CAMMsgListener listener = null;

			for (int i = 0; i < notifyCAMMsgListenerList.size(); i++) {
				listener = (CAMMsgListener) (notifyCAMMsgListenerList
						.elementAt(i));

				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling ca status events.
		 */
		public void addCAMMsgListener(CAMMsgListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyCAMMsgListenerList.size() == 0) {
					natSetCAMMsgCallback(camMsgHandler);
				}
				notifyCAMMsgListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling ca status events.
		 */
		public void removeCAMMsgListener(CAMMsgListener listener) {
			if (notifyCAMMsgListenerList.size() > 0) {
				notifyCAMMsgListenerList.removeElement(listener);
				if (notifyCAMMsgListenerList.size() == 0) {
					natSetCAMMsgCallback(null);
				}
			}
		}
	}

	/**
	 * private internal class for CAM status events.
	 */
	private class CAMStatusHandler {

		/**
		 * Vector for CAM Messages listener.
		 */
		private Vector notifyCAMStatusListenerList = null;

		/* call back method for the native layer */
		public void event(int camID) {

			CAMInfo info = null;
			try {
				info = new CAMInfoImpl(camID);
			} catch (InvalidParameterException e) {
				info = null;
			} catch (CAMException e) {
				info = null;
			}

			if (info != null) {
				for (int i = 0; i < notifyCAMStatusListenerList.size(); i++) {
					((CAMStatusListener) notifyCAMStatusListenerList
							.elementAt(i)).notifyCAMStatus(info);
				}
			}
		}

		/**
		 * Default constructor.
		 * 
		 */
		public CAMStatusHandler() {
			notifyCAMStatusListenerList = new Vector(0, 5);
		}

		private boolean isAlreadyRegistered(CAMStatusListener appListener) {
			boolean alreadyRegisterd = false;
			CAMStatusListener listener = null;

			for (int i = 0; i < notifyCAMStatusListenerList.size(); i++) {
				listener = (CAMStatusListener) (notifyCAMStatusListenerList
						.elementAt(i));

				if (appListener.equals(listener)) {
					alreadyRegisterd = true;
					break;
				}
			}
			return alreadyRegisterd;
		}

		/*
		 * Method to register the listener for handling ca status events.
		 */
		public void addCAMStatusListener(CAMStatusListener listener) {
			if (isAlreadyRegistered(listener) == false) {
				if (notifyCAMStatusListenerList.size() == 0) {
					natSetCAMStatusCallback(camStatusHandler);
				}
				notifyCAMStatusListenerList.addElement(listener);
			}
		}

		/*
		 * Method to de-register the listener for handling ca status events.
		 */
		public void removeCAMStatusListener(CAMStatusListener listener) {
			if (notifyCAMStatusListenerList.size() > 0) {
				notifyCAMStatusListenerList.removeElement(listener);
				if (notifyCAMStatusListenerList.size() == 0) {
					natSetCAMStatusCallback(null);
				}
			}
		}
	}

	public CAMManagerImpl() {
		camMsgHandler = new CAMMsgHandler();
		camStatusHandler = new CAMStatusHandler();
	}

	public CAMList getCAMList() throws CAMException {
		return new CAMListImpl();
	}

	public void registerCAMMsgListener(CAMMsgListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		camMsgHandler.addCAMMsgListener(listener);
	}

	public void deRegisterCAMMsgListener(CAMMsgListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		camMsgHandler.removeCAMMsgListener(listener);
	}

	public void registerCAMStatusListener(CAMStatusListener listener)
			throws InvalidParameterException {
		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		camStatusHandler.addCAMStatusListener(listener);

	}

	public void deRegisterCAMStatusListener(CAMStatusListener listener)
			throws InvalidParameterException {
		if (listener == null) {
			throw new InvalidParameterException(0, "Null listener Object");
		}
		camStatusHandler.removeCAMStatusListener(listener);

	}

	public void requestCAMMsg(int CAMId) throws InvalidParameterException,
			CAMException {

		if (CAMId < 0) {
			throw new InvalidParameterException(0);
		}
		if (natRequestCAMMsg(CAMId) != JNI.OK) {
			throw new CAMException(CAMException.CAM_MESSAGE_REQUEST_FAILED);
		}
	}

	public void destroyCAMMsg(CAMMsg message) throws InvalidParameterException,
			CAMException {

		if (message == null) {
			throw new InvalidParameterException(0);
		}
		final int CAMMsgId = (((CAMMsgImpl) message).getMsgID());

		if (natDestroyCAMMsg(CAMMsgId) != JNI.OK) {
			throw new CAMException(CAMException.CAM_MESSAGE_DESTROY_FAILED);
		}
	}

	private static native void natSetCAMMsgCallback(CAMMsgHandler handler);

	private static native void natSetCAMStatusCallback(CAMStatusHandler handler);

	private static native int natRequestCAMMsg(int CAMId);

	private static native int natDestroyCAMMsg(int CAMMsgId);

}
//[FEATURE_CAM_END]//
