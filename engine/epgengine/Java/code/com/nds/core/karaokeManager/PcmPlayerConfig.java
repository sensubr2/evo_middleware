/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Karaoke
*  Task/Module Name    :  com.nds.core.karaokeManager
*  File Name           : KaraokeActionFailedException
*  Author              : briju mohan
*  Originated          :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
package com.nds.core.karaokeManager;

import com.nds.core.FeatureNotSupportedException;

/**
 * The <code>PcmPlayerConfig </code> class provides an interface to
 * configure the Pcm player attributes
 */
public class PcmPlayerConfig
{
	private int pcmPlayerWeight;

	private static final int MAX_PCMPLAYER_WT = 100;
	private static final int MIN_PCMPLAYER_WT = 0;

	/**
	* Constructor to create PcmPlayerConfig instance to be used by KaraokeManager
	* for configuring the Pcm player
	*/
	public PcmPlayerConfig()
	{
//[FEATURE_KARAOKE_START]//
		if(FeatureNotSupportedException.featureEnabled)
		{
			pcmPlayerWeight = 0;
		}
		else
//[FEATURE_KARAOKE_END]//
		{
			throw new FeatureNotSupportedException(
					FeatureNotSupportedException.FEATURE_KARAOKE);
		}
	}

	/**
	 * Method to set the weight of the pcm player output to be heard
	 *The valid range is 0 - 100. Ex: 100, 70, 30, 10, 0 etc
	 *
	 * @throws IllegalArgumentException
	 *      if the pcm player weight  is not in the valid range
	 */
	public void setPcmPlayerWeight(int weight) throws IllegalArgumentException
	{
//[FEATURE_KARAOKE_START]//
		if((weight < MIN_PCMPLAYER_WT) || (weight > MAX_PCMPLAYER_WT))
		{
			throw new IllegalArgumentException("pcmPlayerWeight not in valid range");
		}
		else
		{
			pcmPlayerWeight = weight;
		}
//[FEATURE_KARAOKE_END]//
	}

	/**
	 * Method to get the pcm player weight configured.
	 *
	 * @return the weight configured
	 */
	int getPcmPlayerWeight()
	{
		return pcmPlayerWeight;
	}
}