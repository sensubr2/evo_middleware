/* ***************************************************************************
 *  Copyright (c) 2002-2003  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.appmgr
 *  File Name           :  ApplicationState.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.12  $$Author:   gibsonw  $$Date:   Sep 09 2003 15:16:36  $
 *
 ******************************************************************************/

package com.nds.core.appmgr;

/**
 * <code>ApplicationState</code> constants are the possible states of an
 * application. The application can be in any of these states.
 */
public interface ApplicationState {
	/** Possible states of the application */
	/**
	 * Application state undefined
	 */
	public static final int UNDEFINED = 0;

	/**
	 * Application state active focussed.
	 *
	 * Application is Active, Visible & in Focus.
	 */
	public static final int FOCUSSED = 1;

	/**
	 * Application state active unfocussed.
	 *
	 * Application is Active, Visible & Not in Focus.
	 */
	public static final int UNFOCUSSED = 2;

	/**
	 * Application state hidden/Minimized.
	 *
	 * Application is Active, Not visible & Not in Focus.
	 */
	public static final int HIDDEN = 3;

	/**
	 * Application state created
	 */
	public static final int CREATED = 4;

	/**
	 * Application state stopped/destroyed.
	 */
	public static final int STOPPED = 5;

	/**
	 * Application state failed.
	 * <li>This state is notfied when the application creation fails.</li>
	 */
	public static final int FAILED = 6;

	/**
	 * Application state loading.
	 *
	 * Application has requested to start and in prcoess of loading.
	 */
	public static final int LOADING = 7;

	/**
	 * Application state pasued.
	 *
	 * Application is Not active, Visible & Not in focus.
	 */
	public static final int PAUSED = 8;

}