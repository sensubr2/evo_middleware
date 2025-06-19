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
 *  File Name           :  Version.java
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
 * The <code>VersionInfo</code> class is used to get the version information
 * of software or hardware components in use by the box. It provides two values:
 * i)The version id(string) and ii)The version date.
 */

public final class VersionInfo {

	/**
	 * Version Id of the component
	 */
	private byte[] id;

	/**
	 * Release date of the component
	 */
	private long date;

	/**
	 * Get a byte array representing the version id
	 * 
	 * @return VersionID of the component
	 */
	public byte[] getID() {
		return id;
	}

	/**
	 * Get a long value representing the release date of the version. This value
	 * should be converted to approriate Date format by the application.
	 * 
	 * @return Release Version Date of the component
	 */
	public long getDate() {
		return date;
	}
}