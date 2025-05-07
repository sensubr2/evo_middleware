/*****************************************************************************
*  Copyright (c) 2020       : SYNAMEDIA TECHNOLOGIES
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Project Name        :SDLM CLIENT
*  Task/Module Name    :SDLM FLASH
*  File Name           :sdlm_flash.c
*  Author              :Balaguru.R
*  Originated          :19/10/2020
*  Description         :MHC_SDLM interactions with Flash to manage CMAF packages
*                       in Flash filesystem(linux based extX file systems)
******************************************************************************/
#ifndef __INC_SDLM_FLASH__
#define __INC_SDLM_FLASH__

#ifdef __cplusplus
extern "C" {
#endif

/*!
 *  \brief  Initialize flash fs
 */
SDLM_INT_STATUS SDLM_FLASH_Init(void);

/*!
 *  \brief  Updates the processed number of packages. If all packages are processed, emits the
  *           apps installed signal to sdlm service
 */
SDLM_INT_STATUS SDLM_FLASH_Update_Packages_Processed(void);


#ifdef __cplusplus
}
#endif

#endif      /* __INC_SDLM_FLASH__ */

