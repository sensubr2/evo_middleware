/* *****************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************
 *                                                                             *
 *  Project Name        :  EPGEngine                                           *
 *  Task/Module Name    :  com.nds.epg.system                                  *
 *  File Name           :  PersonalBitConfigImpl.java                          *
 *  Author              :  Franklin SUvi Jesudhas                              *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :  Provides information on the bits used for a feature *
 *                                                                             *
 ******************************************************************************/

package com.nds.core.epg.system;

import com.nds.epg.system.PersonalBitInfo;

/**
 * <code> PersonalBitInfoImpl </code> Interface to retrieve the personal bits
 * used for a particular feature {@link ClientProfile}.
 * <p>
 * This interface provides methods to get the information of the bit range used
 * in a region for a feature. <br>
 * The bit positions obtained here is a relative value with respect to region. <br>
 * </p>
 */
public class PersonalBitInfoImpl implements PersonalBitInfo {

	private int regionId;
	private int startBitPosition;
	private int endBitPosition;
	private int featureId;

	public PersonalBitInfoImpl(final int featureId) {
		this.regionId = 0;
		this.startBitPosition = 0;
		this.endBitPosition = 0;
		this.featureId = featureId;
	}

	public int getRegionId() {
		return this.regionId;
	}

	public int getStartBitPosition() {
		return this.startBitPosition;
	}

	public int getEndBitPosition() {
		return this.endBitPosition;
	}

	public int getFeatureId() {
		return this.featureId;
	}
}
