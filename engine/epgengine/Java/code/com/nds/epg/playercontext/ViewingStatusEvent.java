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
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  ViewingStatusEvent.java                              *
 *  Author              :  Raghu G                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with viewing status                *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/

package com.nds.epg.playercontext;

import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.VideoGuardMessage;

/**
 * ViewingStatusEvent provides an interface to the application to get the
 * viewing status related information when the CA status notified to the
 * application is of viewing status type for the context. <br>
 * This interface ViewingStatusEvent will no longer return CAMessage in any API.
 * It shall only return VideoGuardMessage. All APIs that return CAMessage shall
 * be @deprecated
 */
public interface ViewingStatusEvent extends CADRMStatusEvent {

	/**
	 * @deprecated please use method
	 *             {@link #getComponentCAMessage(int componentType)} Method
	 *             returns the viewing problem for the primary component of the
	 *             currently tuned service.
	 * 
	 * 
	 * @return The ViewingProblem mask value
	 * @see com.nds.epg.videoguard.CAProblem
	 */
	public int getEventViewingProblem();

	/**
	 * @deprecated please use the method
	 *             {@link #getSecondaryComponentCAMessage()} Method returns the
	 *             secondary component viewing problem of the currently tuned
	 *             service.
	 * 
	 * @return The ViewingProblem mask value. If there is no secondary component
	 *         for the service or there is no viewing problem, it returns 0.
	 */
	public int getEventSecondaryViewingProblem();

	/**
	 * @deprecated please use the method
	 *             {@link #getCurrentViewingProblemStreamComponentType()} Method
	 *             to get the viewing problem associated with a particular
	 *             component of the currently tuned service.
	 * 
	 * @param streamComponentType
	 *            - Component for which the viewing problem is asked for. refer
	 *            {@link com.nds.epg.stream.StreamComponentType} to use the
	 *            component type constants.
	 * 
	 * @throws PlayerContextException
	 *             In case of the given Component type is invalid or unable to
	 *             get the viewing problem for the component.
	 * 
	 * @return viewing problem as defined in the interface
	 *         <code>CAProblem</code>
	 * @see com.nds.epg.videoguard.CAProblem
	 */
	public int getComponentViewingProblem(int streamComponentType)
			throws PlayerContextException;

	/**
	 * @deprecated Please use method <br>{@link #getSecondaryComponentMessage()}
	 *             method will return, current high priority CA message for
	 *             secondary component.
	 * 
	 * 
	 * @return -the current high priority CA message for secondary component If
	 *         there is no CA message for the secondary component, it will
	 *         return CAMessage.CLEAR
	 * 
	 * @throws PlayerContextException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             CA Message.<br>
	 *             Exception will be thrown if this API called for
	 *             CONTENT_PROTECTION_SCHEME_VG_DRM.
	 *             {@link CADRMStatusEvent#CONTENT_PROTECTION_SCHEME_NDS_DRM}
	 */
	public CAMessage getSecondaryComponentCAMessage()
			throws PlayerContextException;

	/**
	 * Method will return, current high priority VideoGuardMessage for secondary
	 * component.
	 * 
	 * 
	 * @return -the current high priority VideoGuardMessage for secondary
	 *         component If there is no VideoGuardMessage for the secondary
	 *         component, it will return VideoGuardMessage.CLEAR
	 * 
	 * @throws PlayerContextException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             VideoGuardMessage <br>
	 *             Exception will be thrown if this API called for
	 *             CONTENT_PROTECTION_SCHEME_VG_DRM.
	 *             {@link CADRMStatusEvent#CONTENT_PROTECTION_SCHEME_NDS_DRM}
	 */
	public VideoGuardMessage getSecondaryComponentMessage()
			throws PlayerContextException;

	/**
	 * @deprecated Please use method {@link #getComponentMessage()} Method will
	 *             return, current high priority CA message for given service
	 *             component.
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
	 * @throws PlayerContextException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             CA Message
	 */
	public CAMessage getComponentCAMessage(int componentType)
			throws PlayerContextException;

	/**
	 * Method will return, current high priority VideoGuardMessage for given
	 * service component.
	 * 
	 * @param componentType
	 *            - component for which viewing problem is asked for. refer
	 *            {@link com.nds.epg.stream.StreamComponentType} to use the
	 *            component type constants.
	 * 
	 * @return -the current high priority VideoGuardMessage for the given
	 *         component. If there is no VideoGuardMessage for the given
	 *         component, it will return VideoGuardMessage.CLEAR
	 * 
	 * @throws PlayerContextException
	 *             Exception will be thrown if this API unable to Retrieve the
	 *             VideoGuardMessage
	 */
	public VideoGuardMessage getComponentMessage(int componentType)
			throws PlayerContextException;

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
