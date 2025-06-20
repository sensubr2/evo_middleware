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
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.videoguard							*
 *  File Name           :  CAStatusImpl.java           							*
 *  Author              :  Ramaraj Bijur                                       	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various CA module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.6  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:10:54  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.epg.videoguard;

import com.nds.core.epg.si.event.DVBEventLocatorImpl;
import com.nds.core.epg.xtvsi.XTVEventLocatorImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.appbase.Locator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

public class CAStatusImpl implements CAStatus {

	private Locator eventLoc;

	/*Array of unknown ca system Id's*/
	private int unknownCASystemIDs[];

	private int cardStatus;

	private int viewingProblem;
	
	private int secondaryViewingProblem;

	private int messageNumber;

	private int entitlementStatus;

	private int entitlementType;

	private int viewingProblemStreamComponentType;

	private int purchasable;
	private boolean clearModeAllowed;

	/**
	 * Consrtuctor for the CAStatusImpl.
	 */
	public CAStatusImpl() {

		try{
			final Stream stream = StreamManager.getInstance().getStream();

				if(stream != null)
				{
					if(stream.getType() == StreamType.LIVE){
						eventLoc = new DVBEventLocatorImpl();
					}
					else if(stream.getType() == StreamType.PLAYBACK
							||	stream.getType() == StreamType.RB_PLAYBACK){
						eventLoc = new XTVEventLocatorImpl();
					}
				}
			}
			catch (StreamException e) {
				e.printStackTrace();
			}
			
		cardStatus = 0;
		viewingProblem = 0;
		secondaryViewingProblem = 0;
		messageNumber = 0;
		clearModeAllowed = false;
		entitlementStatus = 0;
		entitlementType = 0;
		purchasable = 0;
		unknownCASystemIDs = null;
		natGetCurrentCAStatus(this);
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public CAMessage getCAMessage() {
		return (new CAMessageImpl(messageNumber));
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int getEventViewingProblem() {
		return viewingProblem;
	}
	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int getEventSecondaryViewingProblem() {
		return secondaryViewingProblem;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int getComponentViewingProblem(final int streamComponentType) 
						throws VideoGuardException {
		final Integer viewingProblem = new Integer(0);
		
		if( natGetComponentViewingProblem(streamComponentType,viewingProblem) == JNI.ERROR){
			throw new VideoGuardException(VideoGuardException.INVALID_COMPONENT_TYPE);
		}
		return viewingProblem.intValue();
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int getEntitlementStatus() {
		return entitlementStatus;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int getEntitlementType() {
		return entitlementType;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int isPurchasable() {
		return purchasable;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public int getCACardStatus() {
		return cardStatus;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public EventLocator getEventLocator() {
		return (EventLocator) eventLoc;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public boolean isClearModeAllowed() {
		return clearModeAllowed;
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public CAMessage getSecondaryComponentCAMessage()
			throws VideoGuardException {
		return VideoGuardManager.getInstance().getCAMessage(
				secondaryViewingProblem);
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public CAMessage getComponentCAMessage(final int componentType)
			throws VideoGuardException {
		return VideoGuardManager.getInstance().getCAMessage(
				getComponentViewingProblem(componentType));
	}

	/**
	 * @see CAStatus <code>CAStatus</code> for more information.
	 */
	public CAMessage getCAMessage(final int caMessageType)
			throws VideoGuardException, InvalidParameterException {
		if ((caMessageType < CA_MESSAGE_TYPE_CARD_CHAINING)
				|| (caMessageType > CA_MESSAGE_TYPE_CHANNEL_BLOCKED)) {
			throw new InvalidParameterException(0,
					"Invalid CA Message category");
		}
		final int caMessageNumber = natGetCAMessage(caMessageType);

		if (caMessageNumber == JNI.ERROR) {
			throw new VideoGuardException(VideoGuardException.INVALID_CA_STATUS);
		}

		return (new CAMessageImpl(caMessageNumber));
	}

	/** 
	 *	Method to get all the unknwon ca system id's.
	 */
	public int[] getUnknownCASystemId() throws VideoGuardException{

		if (null == unknownCASystemIDs || unknownCASystemIDs.length <= 0){
			throw new VideoGuardException(VideoGuardException.CA_UNKNOWN_CA_SYSTEM_ID_UNAVAILABLE);
		}
		return unknownCASystemIDs;
	}

	/* Method to return Stream Component type of last notified Viewing Problem from CASM.*/
	public int getCurrentViewingProblemStreamComponentType() {
	    return this.viewingProblemStreamComponentType;
	}

	/* Native functions */

	 private static native int natGetCurrentCAStatus(
			CAStatusImpl caStatus);

	 private static native int natGetCAMessage(int caMessageType);

	private static native int natGetComponentViewingProblem(int componentType,Integer viewingProblem);
}
