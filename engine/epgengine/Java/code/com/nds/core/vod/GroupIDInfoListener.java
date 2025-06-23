/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VOD over CABLE
 *  Task/Module Name    :  VOD service Group ID information. 
 *  File Name           :  GroupIDInfoListener.java
 *  Author              :  SHIV KEDIA
 *
 ******************************************************************************/

package com.nds.core.vod;

/**
 * <P>
 * This interface is used to handle VOD serive group ID information events that
 * are triggered to indicate the status and <code>GroupIDInfo</code> for the
 * VOD session.
 * </P>
 * <p>
 * Application can register this listener using
 * {@link com.nds.core.vod.CableSessionParam#addGroupIDInfoListener(GroupIDInfoListener)}
 * </p>
 * and same can be deregister using
 * {@link CableSessionParam#removeGroupIDInfoListener(GroupIDInfoListener)}
 */

public interface GroupIDInfoListener {
	/**
	 * Below interface is used to get the VOD group ID information
	 * asynchronously.
	 */

	/**
	 * This method is callback function for GroudID information and acquisation
	 * status.
	 * 
	 * @param event
	 *            object of {@link #GroupIDEvent)class that contains status and
	 *            {@link #GroupIDInfo} object.
	 */

	public void eventReceived(GroupIDEvent event);
}
