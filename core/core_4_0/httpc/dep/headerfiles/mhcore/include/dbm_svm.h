/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    svm
*  File Name           :    dbm_svm.h
*  Author              :    Rajendran Jothivel
*  Creation Date       :    20/04/12
*
*  Description         :    This file contains the functiopn prototypes of dbman which is exposed to SVM
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   jothivelr  $$Date:   Apr 20 2012 11:51:14  $
*
******************************************************************************/
#ifndef __DBM_SVM_H__
#define __DBM_SVM_H__

BOOLEAN DBMAN_CheckTableAvailabilityFromTid(UBYTE table_id);
DEVICE_NO DBMAN_GetDemuxDeviceNum (XCONNECTION xconnection);

#endif /* __DBM_SVM_H__ */

