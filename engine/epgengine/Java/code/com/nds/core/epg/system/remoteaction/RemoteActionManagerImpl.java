/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.system.remoteAction					*
 *  File Name           :  RemoteActionManagerImpl.java     					*
 *  Author              :  Ashwin N	                                    	    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Manager Class for Remote Actions         			*
 *                                                                            	*
 *                                                                             	*
 ****************************************************************************** */
package com.nds.core.epg.system.remoteaction;

import java.util.Vector;

import com.nds.core.epg.si.event.IPEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.core.epg.system.hd.HDResInfoImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.si.event.IPEventLocator;
import com.nds.epg.system.remoteaction.RemoteActionDataEvent;
import com.nds.epg.system.remoteaction.RemoteActionListener;
import com.nds.epg.system.remoteaction.RemoteActionManager;
import com.nds.epg.system.remoteaction.RemoteActionPDLData;
import com.nds.epg.system.remoteaction.RemoteActionDeviceInfo;
import com.nds.epg.system.remoteaction.RemoteActionResponseEvent;
import com.nds.epg.system.remoteaction.RemoteActionType;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.system.hd.HDResInfo;

public class RemoteActionManagerImpl extends RemoteActionManager {

	private RemoteActionHandler remoteActionHandler = null;

	public RemoteActionManagerImpl() {
		remoteActionHandler = new RemoteActionHandler();
	}

	private class RemoteActionHandler {
		private Vector notifyRemoteActionEventListenerList = null;
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		public void remoteActionEvent(final int source, int type) {
			int maxLoopExceution = 1;			
			/*
			 * Below if condition and for loop to support the deprecated remote
			 * action type PDL_EVENT_BOOKING.
			 */
			if ((source == RemoteActionManager.SOURCE_EMMG)
					&& (type == RemoteActionType.PDL_EVENT_BOOKING_EX)) {
				maxLoopExceution = 2;
			}
			for (int notifyCounter = 0; notifyCounter < maxLoopExceution; notifyCounter++) {
				if ((notifyCounter == 1) && (maxLoopExceution == 2)) {
					type = RemoteActionType.PDL_EVENT_BOOKING;
				}
				final RemoteActionDataEvent actionEvent = getRemoteActionData(
						source, type);
				if (actionEvent != null) {
					handlerState = AbstractListenerUtil.STATE_ACTIVE;
					for (int i = 0; i < notifyRemoteActionEventListenerList
							.size(); i++) {

						final AbstractListener abstractListener = (AbstractListener) notifyRemoteActionEventListenerList
								.elementAt(i);

						if (abstractListener.getState() == AbstractListener.STATE_ALIVE
								&& ((abstractListener.getListenerData() & source) != 0)) {

							((RemoteActionListener) abstractListener
									.getListener())
									.remoteActionNotification(actionEvent);
						}
					}

					if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
						AbstractListenerUtil
								.synchronize(notifyRemoteActionEventListenerList);

						if (notifyRemoteActionEventListenerList.size() == 0) {
							natSetRemoteActionCallback(null);
						}
					}

					handlerState = AbstractListenerUtil.STATE_INACTIVE;
				}
			}
		}

		public RemoteActionHandler() {
			notifyRemoteActionEventListenerList = new Vector(0, 5);
		}

		private RemoteActionDataEvent getRemoteActionData(final int source, final int type) {

			RemoteActionDataEventImpl remoteActionDataEvent = null;
			int retValue = JNI.ERROR;

			switch (type) {
			case RemoteActionType.PERFORM_REBOOT:
			case RemoteActionType.PERFORM_FACTORY_RESET:
			case RemoteActionType.PERFORM_FORMAT_HARD_DISK:
			case RemoteActionType.EXIT_NETFLIX_APPLICATION:
				remoteActionDataEvent = new RemoteActionDataEventImpl(
						source, type, null);
				break;

			case RemoteActionType.SET_AUDIO_STATUS:
			case RemoteActionType.SET_SUBTITLE_STATUS:
			case RemoteActionType.SET_STANDBY_STATUS:
			case RemoteActionType.SET_HDMI_OUTPUT_STATUS:
			case RemoteActionType.SET_URGENT_MESSAGES_ICON_ENABLE_STATUS:
			case RemoteActionType.SET_AUTO_STANDBY_STATUS:
			case RemoteActionType.SET_SPDIF_AUDIO_STATUS:
				final Boolean booleanData = new Boolean(false);
				remoteActionDataEvent = new RemoteActionDataEventImpl(
						source, type, booleanData);
				break;

			case RemoteActionType.SET_AUDIO_VOLUME:
			case RemoteActionType.SET_AUDIO_DELAY:
			case RemoteActionType.SET_SCART_TV_VIDEO_OUTPUT_FORMAT:
			case RemoteActionType.SET_RECORD_START_GUARD_TIME:
			case RemoteActionType.SET_RECORD_END_GUARD_TIME:
			case RemoteActionType.SET_DISK_MANAGEMENT_MODE:
			case RemoteActionType.SET_REVIEW_BUFFER_DEPTH:
			case RemoteActionType.SET_SD_VIDEO_ASPECT_RATIO:
			case RemoteActionType.SET_HD_VIDEO_ASPECT_RATIO:
			case RemoteActionType.SET_SD_VIDEO_CONVERSION_SETTING:
			case RemoteActionType.SET_HD_VIDEO_CONVERSION_SETTING:
			case RemoteActionType.SET_SCART_VCR_VIDEO_OUTPUT_FORMAT:
			case RemoteActionType.SET_REMINDER_NOTIFICATION_TIME:
			case RemoteActionType.SET_REMINDER_AUTO_TUNE_STATUS:
			case RemoteActionType.SET_CHANNEL_BANNER_TIMEOUT:
			case RemoteActionType.SET_PARENTAL_LEVEL:
			case RemoteActionType.SET_HDMI_DIGITAL_AUDIO_FORMAT:
			case RemoteActionType.SET_SPDIF_AUDIO_FORMAT:
			case RemoteActionType.SET_REMOTE_PROTOCOL:
			case RemoteActionType.SET_HDMI_AUDIO_DELAY:
			case RemoteActionType.SET_PDL_PLAYSTART_MODE:
			case RemoteActionType.GET_UI_DIALOG:
				final Integer integerData = new Integer(0);
				remoteActionDataEvent = new RemoteActionDataEventImpl(
						source, type, integerData);
				break;

			case RemoteActionType.SET_HDMI_VIDEO_OUTPUT_RESOLUTION:
				final HDResInfo hdResInfo = new HDResInfoImpl();
				remoteActionDataEvent = new RemoteActionDataEventImpl(
						source, type, hdResInfo);
				break;

			case RemoteActionType.SET_PRIMARY_AUDIO_LANGUAGE:
			case RemoteActionType.SET_SECONDARY_AUDIO_LANGUAGE:
			case RemoteActionType.SET_PRIMARY_SUBTITLE_LANGUAGE:
			case RemoteActionType.SET_SECONDARY_SUBTITLE_LANGUAGE:
			case RemoteActionType.SET_EPG_LANGUAGE:
			case RemoteActionType.LAUNCH_NETFLIX_APPLICATION:
				 remoteActionDataEvent = new RemoteActionDataEventImpl(
						source, type, null);
				break;

			case RemoteActionType.PDL_EVENT_BOOKING:
				final IPEventLocator ipEventLoc = new IPEventLocatorImpl();
				remoteActionDataEvent = new RemoteActionDataEventImpl(source,
						type, ipEventLoc);
				break;

			case RemoteActionType.PDL_EVENT_BOOKING_EX:
			case RemoteActionType.PDL_EVENT_GET_OFFER_DETAILS:
				final RemoteActionPDLData pdlBookingData = new RemoteActionPDLDataImpl();
				remoteActionDataEvent = new RemoteActionDataEventImpl(source,
						type, pdlBookingData);
				break;

            case RemoteActionType.GET_DEVICE_INFORMATION:
                final RemoteActionDeviceInfo deviceinfo= new RemoteActionDeviceInfoImpl();
                remoteActionDataEvent = new RemoteActionDataEventImpl(source,
                type, deviceinfo);
                break;

			case RemoteActionType.PDL_EVENT_REMOVE_BOOKING:
			case RemoteActionType.PDL_EVENT_CONFIRM_BOOKING:
				final XTVEventLocator locator = new XTVEventLocatorImpl();
				final RemoteActionPDLData pdlPurchaseData = new RemoteActionPDLDataImpl(
						locator);
				remoteActionDataEvent = new RemoteActionDataEventImpl(source,
						type, pdlPurchaseData);
				break;

		    case RemoteActionType.SET_PLAYBACK_PIN:
				 remoteActionDataEvent = new RemoteActionDataEventImpl(
						source, type, null);
				break;

			case RemoteActionType.PERFORM_STREAM_PLAY_SET_POSITION:
			case RemoteActionType.PERFORM_STREAM_PLAY_SET_SPEED:
			case RemoteActionType.PERFORM_STREAM_PLAY_STOP:
			case RemoteActionType.PERFORM_STREAM_PLAY_START:
				final RemoteActionStreamPlayDataImpl playRequestData = new RemoteActionStreamPlayDataImpl();
				remoteActionDataEvent = new RemoteActionDataEventImpl(source,
						type, playRequestData);
				break;

			default:
				 break;
    			}

			retValue = natGetRemoteActionData(remoteActionDataEvent);
			if (retValue != JNI.OK)
			{
			    remoteActionDataEvent = null;
			}
			return remoteActionDataEvent;
		}

		public void addRemoteActionListener(final RemoteActionListener listener,
				final int mask) throws NullPointerException, IllegalArgumentException {

			AbstractListener abstractListenerObj = null;

			if (notifyRemoteActionEventListenerList.size() == 0) {
				natSetRemoteActionCallback(this);
			}

			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_TO_ADD, mask);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(listener,
						AbstractListener.STATE_ALIVE, mask);
			}

			if (null == (AbstractListenerUtil.getAbstractListener(
					notifyRemoteActionEventListenerList, listener))) {
				notifyRemoteActionEventListenerList
						.addElement(abstractListenerObj);
			} else {
				throw new IllegalArgumentException(
						"Same listener object passed");
			}
		}

		public void removeRemoteActionListener(final RemoteActionListener listener)
				throws NullPointerException, IllegalArgumentException {

			if (notifyRemoteActionEventListenerList.size() > 0) {

				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(
								notifyRemoteActionEventListenerList, listener);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
						obj.setState(AbstractListener.STATE_TO_REMOVE);
						this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						notifyRemoteActionEventListenerList.removeElement(obj);
					}
				}
				if (notifyRemoteActionEventListenerList.size() == 0) {
					natSetRemoteActionCallback(null);
				}
			}
		}
	}

	public void addRemoteActionListener(final RemoteActionListener listener, final int mask)
			throws NullPointerException, IllegalArgumentException {
		if (listener == null) {
			throw new NullPointerException("Null parameter passed");
		}
		if ((mask < SOURCE_PANORAMA_AGENT) ||
			(mask > (SOURCE_PANORAMA_AGENT | SOURCE_COMPANION_DEVICE | SOURCE_EMMG))) {
			throw new IllegalArgumentException("Invalid mask");
		}
		remoteActionHandler.addRemoteActionListener(listener, mask);

	}

	public void removeRemoteActionListener(final RemoteActionListener listener)
			throws NullPointerException, IllegalArgumentException {
		if (listener == null) {
			throw new NullPointerException("Null parameter passed");
		}
		remoteActionHandler.removeRemoteActionListener(listener);

	}

	public void updateRemoteActionStatus(
			final RemoteActionDataEvent remoteActionDataEvent,
			final int status, final int reason) throws NullPointerException,
			IllegalArgumentException {
		if (remoteActionDataEvent == null) {
			throw new NullPointerException("Null parameter passed");
		}

		if ((status < STATUS_SUCCESS) || (status > STATUS_FAILURE)) {
			throw new IllegalArgumentException("Illegal argument");
		}
		final RemoteActionResponseEvent responseEvent = new RemoteActionResponseEventImpl();
		responseEvent.setReason(reason);
		responseEvent.setStatus(status);
		final RemoteActionDataEventImpl actionEvent = (RemoteActionDataEventImpl) remoteActionDataEvent;
		if (remoteActionDataEvent.getType() == RemoteActionType.PDL_EVENT_BOOKING) {
			actionEvent.setType(RemoteActionType.PDL_EVENT_BOOKING_EX);
			final RemoteActionPDLDataImpl pdlData = new RemoteActionPDLDataImpl();
			pdlData.setEventlocator((IPEventLocator) actionEvent.getData());
			actionEvent.setData(pdlData);
		}

		responseEvent.setRemoteActionDataEvent(actionEvent);
		natSetRemoteActionStatus(responseEvent);
	}

	public void updateRemoteActionStatusEx(
			final RemoteActionResponseEvent remoteActionResponseEvent) {
		if (remoteActionResponseEvent == null) {
			throw new IllegalArgumentException();
		}
		natSetRemoteActionStatus(remoteActionResponseEvent);
	}

       public RemoteActionDataEvent getRemoteActionData(final int source, final int type) {


            RemoteActionDataEvent remoteActionDataEvent = null;

            remoteActionDataEvent = remoteActionHandler.getRemoteActionData(source, type);

            return remoteActionDataEvent;
       }
     
	/* Method is used only for Asynchronous notification to middle ware */
	public RemoteActionDataEvent getUIRemoteActionData() {
		RemoteActionDataEvent remoteActionDataEvent = null;

		/* Middle ware receives unsigned value for synchronous notifications.
		-1 is used to distinguish for an asynchronous notification from synchronous notification */
		final Integer integerData = new Integer(-1);
		remoteActionDataEvent = new RemoteActionDataEventImpl(RemoteActionManager.SOURCE_COMPANION_DEVICE,
				RemoteActionType.GET_UI_DIALOG, integerData);

		return remoteActionDataEvent;
	}

    public void updateApplicationStatus(final int reason)
    {
        final Object appReasonInfo = new Object();

        if ((reason < FAILURE_REASON_USER_PIN_REQUIRED_SERVICE_BLOCKED) ||
            (reason > SUCCESS_REASON_CLEAR_USER_PIN)) {
            throw new IllegalArgumentException("Illegal argument");
        }
        natSetApplicationStatus(appReasonInfo, reason);
    }

    public void updateApplicationStatus(final int reason, final Object appReasonInfo)
    {
        if ((reason < FAILURE_REASON_USER_PIN_REQUIRED_SERVICE_BLOCKED) ||
            (reason > SUCCESS_REASON_CLEAR_USER_PIN)) {
            throw new IllegalArgumentException("Illegal argument");
        }
        natSetApplicationStatus(appReasonInfo, reason);
    }

	private static native void natSetRemoteActionCallback(
			RemoteActionHandler listener);

	private static native int natGetRemoteActionData(
			RemoteActionDataEventImpl remoteActionDataEvent);

	private static native void natSetRemoteActionStatus(
			RemoteActionResponseEvent remoteActionResponseEvent);

    private static native void natSetApplicationStatus(
        Object appReasonInfo, int reason);

}
