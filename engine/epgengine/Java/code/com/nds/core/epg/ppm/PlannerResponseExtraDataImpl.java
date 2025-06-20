/****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.ppm
 *  File Name           :  PlannerResponseExtraDataImpl.java
 *  Author              :  ShrinivasK
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.ppm;

import java.util.Enumeration;
import java.util.Hashtable;

import com.nds.epg.appbase.Locator;
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.system.DiskDuration;
import com.nds.epg.system.DiskSpace;

public class PlannerResponseExtraDataImpl implements PlannerResponseExtraData {

	private final Hashtable responseHash;

	protected PlannerResponseExtraDataImpl() {
		responseHash = new Hashtable();
	}

	protected PlannerResponseExtraDataImpl(final Locator locator,
			final int conflictMask) {
		this();
		if (locator != null) {
			responseHash.put(new Integer(
					PlannerResponseExtraData.DESTINATION_LOCATOR), locator);
		}
		responseHash.put(new Integer(PlannerResponseExtraData.CONFLICT_MASK),
				new Integer(conflictMask));
	}

	protected PlannerResponseExtraDataImpl(final DiskSpace[] diskSpace, final DiskDuration[] diskDuration) {
		this();
		if (diskSpace != null){
			responseHash.put(new Integer(PlannerResponseExtraData.DISK_SPACE),
					diskSpace);
		}
		if( diskDuration != null){
			responseHash.put(new Integer(PlannerResponseExtraData.DISK_DURATION),
				diskDuration);
		}
		
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.ppm.PlannerResponseExtraData#getConflictMask()
	 */
	public int getConflictMask() {
		Integer cMask = (Integer) responseHash.get(new Integer(
				PlannerResponseExtraData.CONFLICT_MASK));
		return cMask.intValue();
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.ppm.PlannerResponseExtraData#getDestinationLocator()
	 */
	public Locator getDestinationLocator() {
		return (Locator) responseHash.get(new Integer(
				PlannerResponseExtraData.DESTINATION_LOCATOR));
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.ppm.PlannerResponseExtraData#getKeys()
	 */
	public Enumeration getKeys() {
		return responseHash.keys();
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.ppm.PlannerResponseExtraData#getValue(int)
	 */
	public Object getValue(int type) {
		return responseHash.get(new Integer(type));
	}
}
