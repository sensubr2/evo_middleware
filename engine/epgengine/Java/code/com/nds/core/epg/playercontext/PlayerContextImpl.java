/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  PiP                                                  *
 *  Task/Module Name    :  com.nds.core.epg.playercontext                       *
 *  File Name           :  PlayerContextImpl.java                               *
 *  Author              :  Ashwin N                                             *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with content streams and           *
 *                          presentation for a particular context               *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.core.epg.playercontext;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.videoguard.VideoGuardMessageImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.playercontext.AddOnRequest;
import com.nds.epg.playercontext.ComponentStatusEvent;
import com.nds.epg.playercontext.Player;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextControl;
import com.nds.epg.playercontext.PlayerContextControlType;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.playercontext.TuneParams;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardMessage;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

public class PlayerContextImpl implements PlayerContext {

    private static final int NUMBER_OF_CONTROLS = 1;

    private int contextID;

    protected PlayerContextImpl() {
        contextID = PlayerContextManagerImpl.CONTEXT_ID_INVALID;
    }

    protected PlayerContextImpl(final int contextID) {
        this.contextID = contextID;
    }

    public void addListener(final PlayerContextStatusListener listener) {
        if (null == listener) {
            throw new IllegalArgumentException();
        }
        PlayerContextStatusHandler.getInstance().addListener(listener,
                this.contextID);
    }

    public void removeListener(final PlayerContextStatusListener listener) {
        if (null == listener) {
            throw new IllegalArgumentException();
        }
        PlayerContextStatusHandler.getInstance().removeListener(listener);
    }

    public int getContextID() {
        return this.contextID;
    }

    public PlayerContextControl getControl(final byte controlType)
            throws PlayerContextException {

        switch (controlType) {
        case PlayerContextControlType.VIDEO:
            return new PlayerContextVideoControlImpl(this.contextID);

        default:
            throw new IllegalArgumentException();
        }
    }

    public PlayerContextControl[] getControls() throws PlayerContextException {
        PlayerContextControl[] playerContextControlArray = new PlayerContextControl[NUMBER_OF_CONTROLS];
        /*
         * Currently only VIDEO control is supported and this needs to be
         * enhanced for all other control types in future
         */
        playerContextControlArray[0] = new PlayerContextVideoControlImpl(
                this.contextID);

        return playerContextControlArray;
    }

	public VideoGuardMessage getHighestPriorityVideoguardMessage()
			throws PlayerContextException {
		int ret = JNI.ERROR;
		VideoGuardMessageImpl vgMessage = new VideoGuardMessageImpl(0);
		ret = natGetHighestPriorityVideoguardMessage(this.contextID, vgMessage);
		if (ret == JNI.ERROR)
			throw new PlayerContextException(PlayerContextException.GET_FAILED);
		return vgMessage;
	}

    public PlayerContextEvent getCurrentStatus(final int eventType)
            throws PlayerContextException {

        PlayerContextEvent playerContextEvent = null;

        switch (eventType) {
        case PlayerContextEventType.EVENT_TYPE_SIGNAL_STATUS:
            playerContextEvent = new SignalStatusEventImpl(this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_TUNE_STATUS:
            playerContextEvent = new TuneStatusEventImpl(this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
            playerContextEvent = new StreamStateEventImpl(this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_CA_UNKNOWN_CAS_STATUS:
            playerContextEvent = new UnknownCASEventImpl(this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS:
            playerContextEvent = new BlockedChannelStatusEventImpl(
                    this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS:
            playerContextEvent = new ViewingStatusEventImpl(this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_CA_OSD_STATUS:
            playerContextEvent = new DisplayMessageEventImpl(this.contextID);
            break;
           
        case PlayerContextEventType.EVENT_TYPE_PURCHASE_STATUS:
            playerContextEvent = new PurchaseStatusCurrentEventImpl(this.contextID);
            break;

        case PlayerContextEventType.EVENT_TYPE_COMPONENT_STATUS:
            /* Only video component is relied upon for PIP use case */
            playerContextEvent = new ComponentStatusEventImpl(this.contextID,
                ComponentStatusEvent.COMPONENT_TYPE_VIDEO);
            break;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_START]//
        case PlayerContextEventType.EVENT_TYPE_SWITCH_BACK:
            playerContextEvent = new SwitchBackDataEventImpl(this.contextID);
            break;
//[FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE_END]//
        default:
            throw new IllegalArgumentException();
        }

        return playerContextEvent;
    }

    public Locator getLocator() throws PlayerContextException {
        Locator locator = null;

        final int streamType = ((StreamStateEvent) (this
                .getCurrentStatus(PlayerContextEventType.EVENT_TYPE_STREAM_STATE)))
                .getStreamType();

        if (streamType == StreamStateEvent.STREAM_TYPE_LIVE) {
            locator = new DVBEventLocatorImpl();
        } else if ((streamType == StreamStateEvent.STREAM_TYPE_PLAYBACK)
                || (streamType == StreamStateEvent.STREAM_TYPE_REVIEW_BUFFER_PLAYBACK)) {
            locator = new XTVEventLocatorImpl();
        }
        if ((null != locator)
                && (JNI.OK != natGetLocator(this.contextID, locator))) {
            throw new PlayerContextException(PlayerContextException.GET_FAILED);
        }
        return locator;
    }

    public Player getPlayer() throws PlayerContextException {
        return new PlayerImpl(this.contextID);
    }

    public boolean isPrimary() {
        boolean isPrimary = false;

        if (JNI.TRUE == natIsPrimary(this.contextID)) {
            isPrimary = true;
        }
        return isPrimary;
    }

	public int select(final Locator locator) throws PlayerContextException {

		final TuneParams tuneParams = new TuneParams();
		final AddOnRequest addOnRequest = new AddOnRequest();

		return select(locator, tuneParams, addOnRequest);
	}

	public int select(final Locator srcLocator, final TuneParams tuneParams,
			final AddOnRequest addOnRequest) throws PlayerContextException {

		if ((srcLocator == null) || (tuneParams == null)
				|| (addOnRequest == null)) {
			throw new IllegalArgumentException();
		}

		final Integer tuneStatus = new Integer(StreamManager.TUNE_INITIATED);
		final Integer conflictHandle = new Integer(
				ResourceConflictManager.INVALID_CONFLICT_IDENTIFER);

		if (JNI.OK != natSelect(srcLocator, this.contextID, tuneStatus,
				conflictHandle, tuneParams, addOnRequest)) {
			if (conflictHandle.intValue() != ResourceConflictManager.INVALID_CONFLICT_IDENTIFER) {
				/* if conflict handle is valid, conflict exists */
				throw new PlayerContextException(
						PlayerContextException.TUNER_NOT_AVAILABLE);
			}
			throw new PlayerContextException(
					PlayerContextException.OPERATION_FAILED);
		}

		return tuneStatus.intValue();
	}
    public void stop() throws PlayerContextException {

        final int xconn = ((PlayerImpl) this.getPlayer()).getXConnection();

        if (JNI.OK != natStop(this.contextID, xconn)) {
            throw new PlayerContextException(
                    PlayerContextException.OPERATION_FAILED);
        }
    }

    public ComponentStatusEvent getComponentStatus(final int componentType)
            throws PlayerContextException {
        if ((componentType < ComponentStatusEvent.COMPONENT_TYPE_VIDEO)
                || (componentType > ComponentStatusEvent.COMPONENT_TYPE_TELETEXT)) {
            throw new IllegalArgumentException();
        }
        return new ComponentStatusEventImpl(this.contextID, componentType);
    }

	public void overrideUserRestrictions(final int userRestrictionMask)
			throws PlayerContextException {
		if ((userRestrictionMask < UserRestrictions.BLOCKED_SERVICE_MASK)
				|| (userRestrictionMask > UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK)) {
			throw new IllegalArgumentException();
		}

		if (JNI.OK != natOverrideUserRestrictions(this.contextID,
				userRestrictionMask)) {
			throw new PlayerContextException(
					PlayerContextException.OPERATION_FAILED);
		}
	}

	public void setZorderPipOverOSD(boolean value) throws PlayerContextException {
        if (JNI.OK != natSetZorderPIPOverOSD(contextID, value)) {
            throw new PlayerContextException(PlayerContextException.SET_FAILED);
        }
    }

	private native int natSelect(Locator srcLocator, int contextID,
			Integer tuneStatus, Integer conflictHandle, TuneParams tuneParams,
			AddOnRequest addOnRequest);

	private native int natGetLocator(int contextID, Locator locator);

	private native int natStop(int contextID, int xconn);

	private native int natIsPrimary(int contextID);

	private native int natOverrideUserRestrictions(int contextID,
			int userRestrictionMask);

	private native int natGetHighestPriorityVideoguardMessage(int contextId,
			VideoGuardMessage vgMessage);
	
	private native int natSetZorderPIPOverOSD(int contextID, boolean enable);
}
