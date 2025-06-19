/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.core.epg.globalsearch
 *  File Name           :  ContentOriginType.java
 *  Author              :  Enen Lobo
 *  Originated          :  20/04/2012
 *
 ******************************************************************************/
package com.nds.core.content;

/**
 * <code>ContentOriginType</code> provides an interface to the application to
 * check where the content originated from.<br>
 * <p>
 * <h5>Content Origin Type can be:</h5>
 * <ol>
 * <li>Local Disk.</li>
 * <li>Home Network.</li>
 * <li>Remote Network.</li>
 * </ol>
 * </p>
 * 
 */
public interface ContentOriginType {
	/**
	 * Content originated from the local STB.
	 */
	public static final int LOCAL = 0;

	/**
	 * Content originated from the Home Network. Ex: Multi Room DVR, Companion
	 * Devices.
	 */
	public static final int HOME_NETWORK = 1;

	/**
	 * Content originated from a remote network. Ex: Network PVR.
	 */
	public static final int REMOTE_NETWORK = 2;
}
