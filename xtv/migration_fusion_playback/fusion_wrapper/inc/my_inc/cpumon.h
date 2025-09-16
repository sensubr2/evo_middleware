/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CPUMON API

  ===========================================================================

  \*****************************************************************************/

#ifndef _CPUMON_H_
#define _CPUMON_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

    /*****************************************************************************\
      \Definitions
      \*****************************************************************************/

    /*===========================================================================*/
    void CPUMON_Init(void);
    /*!<
      \Description: Initialize CPUMON
      \Parameters:
      \Returns: void
      \*===========================================================================*/

    /*===========================================================================*/
    void CPUMON_Enable(void);
    /*!<
      \Description: Enables / disables CPUMON
      \Parameters:
      \Returns: void
      \*===========================================================================*/

    /*===========================================================================*/
    void CPUMON_Disable(void);
    /*!<
      \Description: Enables / disables CPUMON
      \Parameters:
      \Returns: void
      \*===========================================================================*/


    /*===========================================================================*/
    void CPUMON_Calibrate(void);
    /*!<
      \Description: Calibrate CPUMON
      \Parameters:
      \Returns: void
      \*===========================================================================*/


    /*===========================================================================*/
    void CPUMON_Reset(void);
    /*!<
      \Description: Reset
      \Parameters:
      \Returns: void
      \*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /*_CPUMON_H_*/

