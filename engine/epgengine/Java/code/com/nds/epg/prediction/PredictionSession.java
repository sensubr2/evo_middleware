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
 *  File Name           :  PredictionSession.java
 *  Author              :  Vijay Prakash
 *  Originated          :
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author: Vijay Prakash      $$Date:   Oct 05 2015 22:45:02  $
 *
 ******************************************************************************/

package com.nds.epg.prediction;

import com.nds.epg.appbase.Locator;

/**
*	Interface to provide fucntionality of processing predicted content in background.
*/
public interface PredictionSession {

	/**
	 * Method that returns the type of the prediction for which this session is created.
	 * It can be any of the below values {@link PredictedContentManager#PREDICTION_TYPE_LIVE}.
	 *
	 * @return int - type of prediction
	 */
	public int getType();

	/**
	 * Method that returns Maximum allowed content predictions for this session of the given prediction type.
	 *
	 * @return int - Maximum allowed content predictions
	 */
	public int getMaxAllowedPredictions();

	/**
	 * Method to start processing the predicted content in background.
	 * Given prediction set for backgorund processing must contain a set of Homogenous content locators.
	 * If the given prediction is for Live tuning, given services would be attempted for tuning and decoding in 
	 * background, with out displaying AV. AV of this backgorund decoded services would be immediately 
	 * presented to user, when ever user tunes to one these services either for full window / PIP.
	 * 
	 * @param predictionSet
	 *			Array of Homogenous Locators of predicated contents that have to be processed in background.
	 * 			
	 *
	 * @return int - session id.
	 */
	public void startPredictions(Locator[] predictionSet)
						throws PredictionException;

}

