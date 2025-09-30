/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SPACE TV
*  Task/Module Name    :  Date and Time
*  File Name           :  CiNvram.h
*  Author              :  Didier Convenant
*  Originated          :  19/08/2004
*
*  Description         :  Header file to be used for common interface NVRAM
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   convend  $$Date:   Oct 29 2004 14:41:32  $
*
******************************************************************************/

#ifndef DVBCI_NVRAM
#define DVBCI_NVRAM

/*****************************************************************************/
/* Defines                                                                   */
/*****************************************************************************/

#define IRD_SERIAL_NUMBER_LENGTH    (4)
#define MB5_DIGEST_LENGTH           (16)

/*****************************************************************************/
/* typedefs - enumerations                                                   */
/*****************************************************************************/

/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/*****************************************************************************/
/* public function prototypes                                                */
/*****************************************************************************/

NDS_STATUS InitCiNvram(void);
BOOLEAN CheckCamEnablingStatus(void);
NDS_STATUS StoreCamEnablingStatus(BOOLEAN cam_enabling);

/*****************************************************************************/
/* extern statements - data - should be empty                                */
/*****************************************************************************/


#endif /* DVBCI_NVRAM */
