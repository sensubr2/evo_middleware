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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.prediction
 *  File Name           :  PredictionSessionImpl.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author: Vijay Prakash      $$Date:   Oct 05 2015 $
 *
 ******************************************************************************/

//[FEATURE_CONTENT_PREDICTION_START]//

package com.nds.core.epg.prediction;

import com.nds.epg.appbase.Locator;
import com.nds.epg.appbase.JNI;
import com.nds.epg.prediction.PredictedContentManager;
import com.nds.epg.prediction.PredictionSession;
import com.nds.epg.prediction.PredictionException;

/**
*	Implementation class for PredictionSession interface.
*/
public class PredictionSessionImpl implements PredictionSession {
	/**
	 * Prediction type.
	 */
	private int predictionType;

	public PredictionSessionImpl() {
	}

	public PredictionSessionImpl(int type) {
		this.predictionType = type;
	}

	public int getType() {
		return this.predictionType;
	}

	public int getMaxAllowedPredictions() {
		return natGetMaxPredictions(this.predictionType);
	}

	public void startPredictions(Locator[] predictionSet)
						throws PredictionException {
		/* ToDo: Currently implemented for only one Locator. Need to implement it for an Array of Locators. */
		int ret = natStartPredictions(predictionSet[0]);

		if (ret != JNI.OK) {
			throw new PredictionException(PredictionException.RESOURCES_NOT_AVAILABLE);
		}
	}

	private static native int natGetMaxPredictions(int predictionType);
	private static native int natStartPredictions(Locator predictionLoc);
}
//[FEATURE_CONTENT_PREDICTION_END]//

