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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  com.nds.core.epg.diagnostics
 *  File Name           	:  SIDiagnosticsImpl.java
 *  Author              	:  SHIV KEDIA
 *  Originated         		:
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

package com.nds.core.epg.diagnostics;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.SIDiagnostics;
import com.nds.epg.si.event.EventLocator;

/**
 * The implementation of <code>SIDiagnostics</code> interface provides methods
 * to get all the SI diagnostics information
 */

public final class SIDiagnosticsImpl implements SIDiagnostics {

	/**
	 * Get the number of transport stream in different sub tables[NIT/BAT].
	 * 
	 * @return returns number of transport stream available in the passed table
	 *         type.
	 * @throws InvalidParameterException
	 *             when the table type is invalid [ other then
	 *             SUB_TABLE_TYPE_NIT/SUB_TABLE_TYPE_BAT ].
	 */
	public int getNumberOfTSinTable(final byte tableType)
			throws InvalidParameterException, DiagnosticsException {

		if ((tableType < SIDiagnostics.SUB_TABLE_TYPE_NIT)
				|| (tableType > SIDiagnostics.SUB_TABLE_TYPE_BAT)) {
			throw new InvalidParameterException(0, "Invalid Table Type");
		}
		final int numberOfTS = natGetNumberOfTSinTable(tableType);
		if (numberOfTS < 0) {
			throw new DiagnosticsException(0,
					"Get Number of TS in SI Table Failed");
		}
		return numberOfTS;
	}

	/*
	 * see com.nds.epg.diagnostics.SIDiagnostics for further information.
	 */
	public int getTableVersion(final byte tableType,final EventLocator evtLoc)
			throws InvalidParameterException, DiagnosticsException {

		if ((tableType < SIDiagnostics.SUB_TABLE_TYPE_NIT)
				|| (tableType > SIDiagnostics.SUB_TABLE_TYPE_BAT)) {
			throw new InvalidParameterException(0, "Invalid Table Type");
		}
		final int tableVersion = natGetTableVersion(tableType, evtLoc);
		if (tableVersion < 0) {
			throw new DiagnosticsException(0, "Table version retrieval failed");
		}
		return tableVersion;
	}

	/**
	 * This native method populates the Number of TS from the passed table type
	 * 
	 * @param tableType
	 *            Type of the Table [NIT/BAT]
	 * 
	 * @return number of TS or status depending on parameter
	 */
	 private static native int natGetNumberOfTSinTable(
			byte tableType);

	 private static native int natGetTableVersion(byte tableType,
			EventLocator evtLoc);
}
