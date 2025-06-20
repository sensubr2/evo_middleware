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
 *  File Name           :  PredictedContentManagerImpl.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 *  Description         :  Implementation class for PredictedContentManager.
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

import com.nds.epg.prediction.PredictedContentManager;
import com.nds.epg.prediction.PredictionSession;
import com.nds.epg.prediction.PredictionException;
import java.util.Hashtable;

public class PredictedContentManagerImpl extends PredictedContentManager{

	/*
	 * Hashtable to maintain the Prediction Sessions created by Application. This is
	 * to avoid creation of multiple Prediction Sessions for same prediction type,
	 * thereby ensuring a unique Prediction Session creation for each prediction type.
	 */
	private Hashtable predictionSessionMap = null;

	
	public PredictedContentManagerImpl() {
		predictionSessionMap = new Hashtable();
	}

	public PredictionSession getPredictionSession(int predictionType)
				throws PredictionException {
		PredictionSession predictionSession = null;

		if (predictionType != PredictedContentManager.PREDICTION_TYPE_LIVE) {
			throw new PredictionException(PredictionException.PREDICTION_TYPE_NOT_SUPPORTED);
		}

		if (predictionSessionMap.containsKey(new Integer(predictionType))) {
			predictionSession = (PredictionSession) predictionSessionMap.get(new Integer(predictionType));
		} else {
			predictionSession = new PredictionSessionImpl(predictionType);
			predictionSessionMap.put(new Integer(predictionType), predictionSession);
		}

		return predictionSession;
	}
}
//[FEATURE_CONTENT_PREDICTION_END]//

