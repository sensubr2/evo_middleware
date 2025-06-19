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
 *  Task/Module Name    :  com.nds.epg.prediction
 *  File Name           :  PredictedContentManager.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 *  Description         :  Interface that provides Content Prediction functionality *
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author: Vijay Prakash      $$Date:   Oct 05 2015 22:45:02  $
 *
 ******************************************************************************/

package com.nds.epg.prediction;

import com.nds.core.FeatureNotSupportedException;
//[FEATURE_CONTENT_PREDICTION_START]//
import com.nds.core.epg.prediction.PredictedContentManagerImpl;
//[FEATURE_CONTENT_PREDICTION_END]//

/**
*	Class to handle background processing of predicted content.
*/
public abstract class PredictedContentManager {

	/**
	 * Prediction Type.
	 */
	public static final int PREDICTION_TYPE_LIVE = 1;

	/*
	 * Private static instance of the PredictedContentManager.
	 */
	private static PredictedContentManager _Instance = null;

	/**
	 * Method returns Singleton PredictedContentManager.
	 * 
	 * @return an Instance of the PredictedContentManager.
	 */
	public static PredictedContentManager getInstance() {
//[FEATURE_CONTENT_PREDICTION_START]//
		if (FeatureNotSupportedException.featureEnabled){
			if (_Instance == null) {
				_Instance = new PredictedContentManagerImpl();
			}
			return _Instance;
		}
		else
//[FEATURE_CONTENT_PREDICTION_END]//
		{
			throw new FeatureNotSupportedException(FeatureNotSupportedException.FEATURE_CONTENT_PREDICTION);
		}
	}

	/**
	 * Method to get Prediction Session to process the predicted content in background.
	 * 
	 * @param predictionType
	 *			Typre of prediction. At current it can be only {@link #PREDICTION_TYPE_LIVE}
	 * @return PredictionSession.object
	 */
	public abstract PredictionSession getPredictionSession(int predictionType)
					throws PredictionException;
}

