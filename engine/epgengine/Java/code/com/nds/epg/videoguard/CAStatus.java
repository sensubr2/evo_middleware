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
 *  Task/Module Name    :  com.nds.epg.videoguard								*
 *  File Name           :  CAStatus.java 	     								*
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
 *  $Revision:   1.4  $$Author:   barathirajab  $$Date:   Apr 30 2007 18:35:34  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.videoguard;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventLocator;

/**
 * The <code>CAStatus</code> provides information on the current status of the
 * set top box, related to conditional access.
 * 
 * <p>
 * At any given time there could be different CA conditions prevailing for the
 * current watched event or for a future event. There could be card related
 * problems, viewing problems, and purchase problems. The state of conditional
 * access for a given service or program is known as CA Status. A change in the
 * CA status is notified through <code>CAStatusListener</code> interface.
 * </p>
 * <p>
 * A service has primary and secondary components based on service type. For a
 * digital TV service, audio and video would be the primary components and data
 * component would be classified as secondary. For a pure interactive service
 * the data component would be the primary component. The CAStatus could be
 * different for the primary and secondary components and system behavior would
 * need to vary accordingly. This interface provides CA status information for
 * primary as well as secondary components.
 * </p>
 * <p>
 * If multiple CA problems exist at the same time the underlying middleware
 * prioritizes and sends only the highest priority problem notification.
 * 
 * @see com.nds.epg.videoguard.CAProblem </p>
 */
public interface CAStatus {
	/**
	 * CA message category for Card chaining.
	 */
	public static final int CA_MESSAGE_TYPE_CARD_CHAINING = 0;

	/**
	 * CA message category for Card problem.
	 */
	public static final int CA_MESSAGE_TYPE_CARD_PROBLEM = 1;

	/**
	 * CA message category for Viewing problem.
	 */
	public static final int CA_MESSAGE_TYPE_VIEWING_PROBLEM = 2;

	/**
	 * CA message category for osd Display.
	 */
	public static final int CA_MESSAGE_TYPE_DISPLAY = 3;

	/**
	 * CA message category for PPV.
	 */
	public static final int CA_MESSAGE_TYPE_PPV = 4;

	/**
	 * CA message category for Channel Blocked.
	 */
	public static final int CA_MESSAGE_TYPE_CHANNEL_BLOCKED = 5;

	/**
	* CA Service Subscription status INVALID.
	*/
	public static final int CA_SUBSCRIPTION_INVALID = 0;

	/**
	* CA Service Subscription status VALID.
	*/
	public static final int CA_SUBSCRIPTION_VALID = 1;

	/**
	 * Method returns the viewing problem for the primary component of the
	 * currently tuned service.
	 * 
	 * 
	 * @return The ViewingProblem mask value
	 * @see com.nds.epg.videoguard.CAProblem
	 */
	public int getEventViewingProblem();

	/**
	 * Method returns the secondary component viewing problem of the currently
	 * tuned service.
	 * 
	 * @return The ViewingProblem mask value. If there is no secondary component
	 *         for the service or there is no viewing problem, it returns 0.
	 */
	public int getEventSecondaryViewingProblem();

	/**
	 *Method to get the viewing problem associated with a particular component
	 * of the currently tuned service.
	 * 
	 * @param streamComponentType
	 *            - Component for which the viewing problem is asked for. refer
	 *            {@link com.nds.epg.stream.StreamComponentType} to use the
	 *            component type constants.
	 * 
	 * @throws VideoGuardException
	 *             In case of the given Component type is invalid or unable to
	 *             get the viewing problem for the component.
	 * 
	 * @return viewing problem as defined in the interface
	 *         <code>CAProblem</code>
	 * @see com.nds.epg.videoguard.CAProblem
	 */
	public int getComponentViewingProblem(int streamComponentType)
			throws VideoGuardException;

	/**
	 * This method returns the purchase related Entitlement Status of the
	 * currently tuned service. Entitlement Status indicates if subscriber is
	 * entitled to view the event having purchased it already, or has already
	 * viewed it. This information is useful when displaying purchase history
	 * information.
	 * 
	 * @return integer containing the Entitlement status value
	 * @see com.nds.epg.videoguard.EntitlementStatus
	 */
	public int getEntitlementStatus();

	/**
	 * Method returns the EntitlementType of the currently tuned service.
	 * 
	 * @return the <EntitlementType> mask value
	 * @see com.nds.epg.videoguard.EntitlementType
	 */
	public int getEntitlementType();

	/**
	 * Method returns the Purchase status of the currently tuned service.
	 *
	 * @return the <Purchase> mask value
	 */
	 public int isPurchasable();
	 
	/**
	 * Method returns the current card status.
	 * 
	 * @return The status of the CA card.
	 * @see com.nds.epg.videoguard.CACardStatus
	 */
	public int getCACardStatus();

	/**
	 * Method will return the event Locator associated with this CAStatus
	 * object. It could be a currently decoding program or a future event.
	 * 
	 * @return The EventLocator of current object.
	 */
	public EventLocator getEventLocator();

	/**
	 * Method will return whether clear mode viewing is allowed or not. If clear
	 * mode viewing permission is not allowed, it means that free to air
	 * (unscrambled) events cannot be viewed without smart card inserted in the
	 * set top box.
	 * 
	 * @return TRUE, if CA clear mode viewing allowed, FALSE otherwise
	 */
	public boolean isClearModeAllowed();

	/**
	 * Method will return the current CA Message from CA Status. The message
	 * returned is that corresponding to the highest priority CAProblem.<br>
	 * 
	 * NOTE : Application should use this API for getting message Id for
	 * the Viewing problem, which is notified in CAStatusListener.This should
	 * not be used with purchase problems
	 * 
	 * @return The current CA Message from CA Status.
	 * 
	 */
	public CAMessage getCAMessage();

	/**
	 * Method will return, current high priority CA message for secondary
	 * component.
	 * 
	 * 
	 * @return -the current high priority CA message for secondary component If
	 *         there is no CA message for the secondary component, it will
	 *         return CAMessage.CLEAR
	 * 
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             CA Message
	 */
	public CAMessage getSecondaryComponentCAMessage()
			throws VideoGuardException;

	/**
	 * Method will return, current high priority CA message for given service
	 * component.
	 * 
	 * @param componentType
	 *            - component for which viewing problem is asked for. refer
	 *            {@link com.nds.epg.stream.StreamComponentType} to use the
	 *            component type constants.
	 * 
	 * @return -the current high priority CA message for the given component. If
	 *         there is no CA message for the given component, it will return
	 *         CAMessage.CLEAR
	 * 
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             CA Message
	 */
	public CAMessage getComponentCAMessage(int componentType)
			throws VideoGuardException;

	/**
	 * Method will return current high priority CA message for given CA message
	 * category.
	 * 
	 * @param caMessageType
	 *            CA message category. The CA message category constants are
	 *            defined in this class.
	 * 
	 * @return -the current high priority CA message from CA status for given CA
	 *         message category. If there is no CA message for the given CA
	 *         message category, it will return CAMessage.CLEAR
	 * 
	 * @throws InvalidParameterException
	 *             In case the CA message category is invalid.
	 * 
	 * @throws VideoGuardException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             CA Message
	 */
	public CAMessage getCAMessage(int caMessageType)
			throws VideoGuardException, InvalidParameterException;

	/**
	 * Method can be used to query all the unknown CA system ID if application
	 * gets CA message indicating Unknown CA system ID. This is posted if the
	 * elementary stream is scrambled with some other (other then current CA
	 * System IDs) CA System.
	 * 
	 * @return Integer array that represent the unknown CA system id's. Size of
	 *         array denotes number of unknown CA system ID.
	 * @throws VideoGuardException
	 *             : If number of available unknown CA system id is 0.
	 */
	public abstract int[] getUnknownCASystemId() throws VideoGuardException;

	/**
	 * Method will return Component type of last notified Viewing Problem from
	 * conditional access system.
	 * 
	 * @return - integer : latest notified Viewing Problem's
	 *         StreamComponentType.
	 * @see com.nds.epg.stream.StreamComponentType
	 * 
	 */
	public int getCurrentViewingProblemStreamComponentType();
}