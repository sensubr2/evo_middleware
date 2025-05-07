/*****************************************************************************
*  Copyright (c) 2017  : CISCO
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Tech Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  voice recognition
*  File Name           :  vad_stubs.c
*  Author              :  Uvaraja Pandian
*  Originated          :  20/02/2017 13:35:55
*
*  Description         : The voice activity detector
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   upandian  $$Date:   feb 20 2017 15:16:56  $
*
******************************************************************************/

/* Gerneral includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"

#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "corehdi.h"
#include "coredbg.h"

#include "voice_detector.h"
#include "vad_internal.h"
#include "vad_opusadpcm.h"
#include "opusvad.h"

OpusVAD* opusvad_create(int *error)
{
    return NULL;
}

int opusvad_get_frame_size(OpusVAD *vad)
{
    return -1;
}

int opusvad_destroy(OpusVAD *vad)
{
    return -1;
}

int opusvad_process_audio_adpcm(OpusVAD *vad, unsigned char *frame, unsigned int num_samples, int high_nibble_first)
{
    return -1;
}

int opusvad_get_vad_result(OpusVAD *vad, int *result, unsigned int *sample_pos)
{
    return -1;
}

