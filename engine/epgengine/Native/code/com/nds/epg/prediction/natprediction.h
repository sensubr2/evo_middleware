/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPG Engine
*  Task/Module Name    :  VM native methods
*  File Name           :  natprediction.h
*  Author              :  Vijay Prakash
*  Originated          :  
*
*  Description         :  Native header file for Prediction module
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vijayp  $$Date:   Oct 13 2015        $ *
*
******************************************************************************/

#ifndef _NAT_PREDICTION_H_
#define _NAT_PREDICTION_H_

#define NATPREDICTION_natGetMaxPredictions			\
		Java_com_nds_core_epg_prediction_PredictionSessionImpl_natGetMaxPredictions

#define NATPREDICTION_natStartPredictions			\
		Java_com_nds_core_epg_prediction_PredictionSessionImpl_natStartPredictions

 void com_nds_core_epg_prediction_shutdown(void);
#endif  /* _NAT_PREDICTION_H_ */

