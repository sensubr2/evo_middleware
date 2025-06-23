/* ***************************************************************************
 *  Copyright (c) 2005  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.diagnostics
 *  File Name           :  DownloadStatus.java
 *  Author              :  LatishG
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.epg.diagnostics;

/**
 * This <code>DownloadStatus</code> interface defines the possible statuses of
 * a software download. The status of the software download can be queried
 * through the StatusDiagnositcs interface.
 */

public interface DownloadStatus {

	/**
	 * Idle status of download
	 */
	public static final int IDLE = 0;

	/**
	 * Download Status, represents Download is in progress
	 */
	public static final int RUNNING = 1;

	/**
	 * Download Status, represents Download is aborted
	 */
	public static final int ABORTED = 2;

	/**
	 * Download Status, represents Download is currently waiting for user
	 * response
	 */
	public static final int WAIT_USER = 3;

	/**
	 * Download Status, represents Download is currently waiting for service
	 */
	public static final int WAIT_SERVICE = 4;

	/**
	 * Download Status, represents Download is currently waiting in a section
	 */
	public static final int WAIT_SECTION = 5;

	/**
	 * Download Status, represents Download is completed
	 */
	public static final int FINISHED = 6;
}