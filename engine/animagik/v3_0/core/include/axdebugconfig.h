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
*  Author              :  Uvaraja Pandian
*  Originated          :
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
***************************************************************************************/
#ifndef AX_DEBUG_CONFIG_H_INCLUDED
#define AX_DEBUG_CONFIG_H_INCLUDED

#define AX_DEBUG_MATRIX                                                                         \
{                                                                                               \
/*  FTL 0, ERR 1, WRN 2, CTN 3, MJR 4, N/A 5, FRQ 6, N/A 7, N/A 8, API 9  */                    \
   { TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_ANIMATOR */    \
   { TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_ANIM */        \
   { TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_EFFECT */      \
   { TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}, /* MOD_IF */          \
   { TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE}  /* MOD_MEM */         \
}

#endif  /*AX_DEBUG_CONFIG_H_INCLUDED*/

