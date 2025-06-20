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
 *  Project Name        :  DRM                                                  *
 *  Task/Module Name    :  com.nds.epg.playercontext                            *
 *  File Name           :  CADRMStatusEvent.java                       *
 *  Author              :  Bharathi S                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with CA and DRM event status *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************/
package com.nds.epg.playercontext;

import com.nds.epg.videoguard.VideoGuardMessage;

/**
 * The <code>CADRMStatusEvent</code> provides information on the current status of
 * the set top box, related to conditional access, based on the context.
 * 
 * <p>
 * At any given time there could be different CA conditions prevailing for the
 * current watched event or for a future event. There could be viewing problems
 * and purchase problems. The state of conditional access for a given service or
 * program is known as CA/DRM Status. A change in the CA/DRM status is notified through
 * <code>CADRMStatusEvent</code> interface.
 * </p>
 * <p>
 * A service has primary and secondary components based on service type. For a
 * digital TV service, audio and video would be the primary components and data
 * component would be classified as secondary. For a pure interactive service
 * the data component would be the primary component. The CADRMStatus could be
 * different for the primary and secondary components and system behavior would
 * need to vary accordingly. This interface provides CA/DRM status information for
 * primary as well as secondary components.
 * 
 * The application can get the type of content protection scheme for which
 * notification has arrived. Currently type includes
 * {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_CA} and
 * {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_DRM}
 * </p>
 * <p>
 * 
 * If multiple CA/DRM problems exist at the same time the underlying middleware
 * prioritizes and sends only the highest priority problem notification.
 * 
 * @see com.nds.epg.videoguard.CAProblem </p>
 */
public interface CADRMStatusEvent extends PlayerContextEvent {

	/**
	 * Method will return the current VideoGuard Message from CA/DRM Status
	 * related to the context on which the event is being viewed. The message
	 * returned is that corresponding to the highest priority CAProblem.
	 * 
	 * @return The current VideoGuardMessage from CA/DRM Status.
	 * @see com.nds.epg.videcom.nds.epg.videoguard.CAMessagee getMessage();
	 * 
	 *      Returns the content protection scheme for which this notification
	 *      has arrived. It can currently return either
	 *      {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_CA} or
	 *      {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_DRM}
	 */
	public int getContentProtectionScheme();
	
	/**
     * Method will return the current CA Message from CA Status related to the
     * context on which the event is being viewed. The message returned is that
     * corresponding to the highest priority CAProblem.
     * 
     * @return The current CA Message from CA Status.
     * @see com.nds.epg.videoguard.VideoGuardMessage
     */
    public VideoGuardMessage getMessage();
    

}
