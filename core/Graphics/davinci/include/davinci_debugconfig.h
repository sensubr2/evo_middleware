/* *************************************************************************************
*  Copyright (c) 2010  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Davinci
*  File Name           :  davincidebug.h
*  Description         :  Interface to define macros for logging
*  Author              :  Shailesh Alva
*  Originated          :
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
***************************************************************************************/
#ifndef DAVINCIDEBUG_CONFIG_H_INCLUDED
#define DAVINCIDEBUG_CONFIG_H_INCLUDED

#define DAVINCI_DEBUG_MATRIX                                                                \
{                                                                                           \
/*  FTL 0, ERR 1, WRN 2, CTN 3, MJR 4, N/A 5, FRQ 6, N/A 7, N/A 8, API 9  */                \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_FON */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_DAL */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_IMG */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_LGC */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_DV3 */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_STT */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_REF */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE},  /* MOD_MEM */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  TRUE},  /* MOD_PRF */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  FALSE}, /* MOD_PLN */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  FALSE},  /* MOD_3D */    \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  FALSE}, /* MOD_SRV */   \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  FALSE},  /* MOD_CHE */   \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  FALSE},  /* MOD_TRD */   \
   { TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,  FALSE},  /* MOD_FP */    \
   { TRUE,  TRUE,  TRUE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,   TRUE}  /* MOD_FPS */    \
}

#endif  

