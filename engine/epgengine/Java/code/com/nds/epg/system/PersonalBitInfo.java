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
 *  File Name           :  PersonalBitConfig.java                              *
 *  Author              :  Franklin SUvi Jesudhas                              *
 *  Originated          :                                                      *
 *                                                                             *
 *  Description         :  Provides information on the bits used for a feature *
 *                                                                             *
 ******************************************************************************/

package com.nds.epg.system;

/**
 * <code> PersonalBitInfo </code> Interface to retrieve the personal bits used
 * for a particular feature {@link ClientProfile}.
 * <p>
 * This interface provides methods to get the information of the bit range used
 * in a region for a feature. <br>
 * The bit positions obtained here is a relative value with respect to region. <br>
 * </p>
 */
public interface PersonalBitInfo {

	/**
	 * To retrieve the smart card region id.
	 *
	 * @return - Region Id of the bits.
	 *
	 */
	int getRegionId();

	/**
	 * To retrieve the Start Bit position.
	 *
	 * @return - Start Bit Position an offset value in the specified region.
	 *
	 */
	int getStartBitPosition();

	/**
	 * To retrieve the End Bit position.
	 *
	 * @return - End Bit Position an offset value in the specified region.
	 *
	 */
	int getEndBitPosition();

	/**
	 * To retrieve the feature id for which the personal bit info is obtained.
	 *            The following features are currently supported <br>
	 *            {@link ClientProfile#FEATURE_ID_COMPANION_DEVICE} <br>
	 *            {@link ClientProfile#FEATURE_ID_MRDVR} <br>
	 *            {@link ClientProfile#FEATURE_ID_REMOTE_UI} <br>
	 *
	 * @return - Feature Id value.
	 *
	 */
	int getFeatureId();
}
