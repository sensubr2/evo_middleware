/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  svm_trans.h
*  Author              :  Karthickr
*  Originated          :  29/05/2013
*
*  Description         : Interface to the
*
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


#ifndef SMV_TRANSCODER_H_INCLUDED
#define SMV_TRANSCODER_H_INCLUDED

void SVM_TranscoderInit(void);
extern STATUS ActionInitiatePlayToHttp(void *payload);
#endif /* !SMV_TRANSCODER_H_INCLUDED*/

