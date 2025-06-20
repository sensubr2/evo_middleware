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
 *  File Name           :  SoftwareDiagnostics.java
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
 * The <code>SoftwareDiagnostics</code> provides an interface to get the
 * software diagnostics information
 */

public abstract class SoftwareDiagnostics {

	/**
	 * Name of the SoftwareDiagnostics component
	 */
	protected String ComponentName;

	/**
	 * Version Id of the software component
	 */
	protected String VersionID;

	/**
	 * Processor type that the software component built for
	 */
	protected String ProcType;

	/**
	 * Determines the type of build (PRODUCT/DEBUG) of the software component
	 */
	protected String BuildType;

	/**
	 * The rcsId associated with the software component
	 */
	protected byte[] VersionByteArray;

	/**
	 * Release date of the software component
	 */
	protected long VersionDate;

	/**
	 * Gets the rcsId of the software component
	 * 
	 * @return unparsed ByteArray that contains the complete rcsID
	 */
	public byte[] getVersionByteArray() {
		return VersionByteArray;
	}

	/**
	 * Gets the Component Name of the software component
	 * 
	 * @return ComponentName
	 */
	public String getComponentName() {
		return ComponentName;
	}

	/**
	 * Gets the version of the software component
	 * 
	 * @return VersionID of the software component
	 */
	public String getVersionID() {
		return VersionID;
	}

	/**
	 * Gets the processor type that the software component was built for
	 * 
	 * @return processor type that the software component
	 */
	public String getProcType() {
		return ProcType;
	}

	/**
	 * Gets the type of Build of the software component
	 * 
	 * @return type of Build. Possible Values - PRODUCT , DEBUG
	 */
	public String getBuildType() {
		return BuildType;
	}

	/**
	 * Gets the release date of the software component
	 * 
	 * @return Release date ( time in seconds )
	 */
	public long getVersionDate() {
		return VersionDate;
	}

	/*
	 * Sets the debug options for the software component of ID <code>componentID</code>
	 * 
	 * @param componentID Identifier that determines the software component
	 * @param flag Debug options
	 */
	// public void setDebug(byte componentID, byte flag) {
	// }
}
