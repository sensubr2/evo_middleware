/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Fusion 1 (F1)
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  drvaudioout.h
*  Author              :  Edd Beale
*  Originated          :  30/08/2005
*
*  Description         :  Internal header file for Audio Output Module
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:50  $
*
******************************************************************************/
#ifndef DRVAUDIOOUT_H_INCLUDED
#define DRVAUDIOOUT_H_INCLUDED

#include <stdint.h>
#include <stdbool.h>

#include <common.h>

#include "type.h"
#include "hditype.h"

extern HDI_STATUS AoAttachDecoder(uint8_t decoderNumber);
extern HDI_STATUS AoDownMixControl(int control);

#endif /* DRVAUDIOOUT_H_INCLUDED */
