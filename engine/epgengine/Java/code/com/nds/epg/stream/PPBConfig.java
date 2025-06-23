/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.stream									*
 *  File Name           :  PPBConfig.java    									*
 *  Author              :  Latish Gianchandani                                 	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 ****************************************************************************** */

package com.nds.epg.stream;

//[FEATURE_IP_PDL_START]//
import com.nds.core.epg.stream.PPBConfigImpl;
//[FEATURE_IP_PDL_END]//
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.FeatureNotSupportedException;

/**
 * <p>
 * This interface deals with Progressive playback configuration.
 * </p>
 * <p>
 * PPB Configuration contain T0,Tr and Tf. T0 is time required to download. Tr
 * is required resident. Tf is required future playback time. There are total
 * three sets of Progressive playback configurations. There could be two sets of
 * values (T0, Tr, Tf) customized by the broadcaster through EMMs. One is a
 * default set.
 * 
 */
public abstract class PPBConfig {

	/**
	 * This indicates T0, Tr, Tf values to be taken from "default set".
	 */
	public static final int PLAYBACK_POSSIBLE_MODE_USE_DEFAULT_PARAMS = 1;

	/**
	 * This indicates user defined Set 1 values for T0, Tr and Tf.
	 */
	public static final int PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET1 = 2;

	/**
	 * This indicates user defined Set 2 values for T0, Tr and Tf.
	 */
	public static final int PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET2 = 3;

	private static PPBConfig instance = null;

	public static final boolean featureEnabled = true;

	/**
	 * Get the instance of PPBConfig.
	 * 
	 * @param ppbMode
	 *            - from which set the values of T0, Tr and Tf should be
	 *            selected: default, Set1 or Set2.
	 * @return PPBConfig object
	 * @throws InvalidParameterException if ppbMode is not one of the above
	 */
	public static PPBConfig getPPBConfig(int ppbMode)
			throws InvalidParameterException {

//[FEATURE_IP_PDL_START]//
		if(featureEnabled){
			instance = new PPBConfigImpl(ppbMode);
			return instance;
		}else
//[FEATURE_IP_PDL_END]//
               {		
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_IP_PDL);
                }

	}

	/**
	 * Get the PPB mode.
	 * 
	 * @return integer indicating if the progressive playback parameters are
	 *         configured to default, set1 or set2.
	 */
	public abstract int getPPBMode();

	/**
	 * Set the PPB mode.
	 * 
	 * @param mode
	 *            to set the progressive playback parameters. Could be
	 *            PLAYBACK_POSSIBLE_MODE_USE_DEFAULT_PARAMS,
	 *            PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET1 or
	 *            PLAYBACK_POSSIBLE_MODE_USER_DEFINED_SET2.
	 * @throws InvalidParameterException
	 *             if the mode is invalid.
	 */
	public abstract void setPPBMode(int mode) throws InvalidParameterException;

	/**
	 * Get the stream offset set for this Config obect.
	 * 
	 * @return - the offset set.
	 */
	public abstract int getOffset();

	/**
	 * Set the stream offset for the PPBconfig. This offset will be used by the
	 * progressive playback computation algorithm.
	 * 
	 * @param offset
	 */
	public abstract void setOffset(int offset);
}
