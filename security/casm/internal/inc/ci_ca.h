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
*  Project Name        :  WORLDSAT
*  Task/Module Name    :  DVBCI CA
*  File Name           :  ci_ca.h
*  Author              :  Didier Convenant
*  Originated          :  03  March 2004
*
*  Description         :  Header file to be used for common interface ca
*                       :  management.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   convend  $$Date:   Oct 29 2004 14:39:20  $
*
******************************************************************************/

#ifndef CI_CA
#define CI_CA

/*****************************************************************************/
/* Defines                                                                   */
/*****************************************************************************/
#define NUMBER_MAX_OF_CA_SYSTEM_ID        (255)

/* Mean the table_id plus the two length bytes */
#define PMT_HEADER_LENGTH                (3)

/* Length in bytes of the CRC field */
#define CRC_LENGTH                        (4)

/* CA system ID not defined */
#define NO_CA_SYSTEM_ID                    (0xFFFF)

#define INVALID_NO_OF_TUNERS 	(0x0)  		/* Invalid number of tuners */
#define MAX_TUNERS				(0x4)		/* Maxuimum number of Tuners */
#define INVALID_TUNER_ID    	(0xffff)	/* Invalid Tuner Id */

#define INVALID_SLOT_ID			(0xFFFF)

/*****************************************************************************/
/* typedefs - enumerations                                                   */
/*****************************************************************************/
typedef enum
{
    CAM_CA_NO_INIT,
    CAM_CA_REGISTERED,
    CAM_CA_NEED_PMT

} CAM_CA_STATE;
/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/
typedef struct cam_ca_system_id_list
{
    USHORT number_of_ca_system_id;
    USHORT cam_ca_system_id[NUMBER_MAX_OF_CA_SYSTEM_ID];

} CAM_CA_SYSTEM_ID_LIST;

/*****************************************************************************/
/* public function prototypes                                                */
/*****************************************************************************/
NDS_STATUS EnableCam(BOOLEAN cam_enabling);
NDS_STATUS CamChangeChannel(UBYTE *pmt,USHORT pmt_length);
BOOLEAN AddPidForCam(USHORT pid);
BOOLEAN ResetPidForCam(void);
BOOLEAN SetNdsCaForCam(void);
BOOLEAN SetCamCaForCam(BOOLEAN cam_enabled);
BOOLEAN IsCamCaPresent(void);
BOOLEAN SetCamStatus(BOOLEAN cam_enabled);
BOOLEAN GetCamStatus(BOOLEAN *cam_enabled);

extern void ActionCasm_EnableCam(BOOLEAN * state);

#if CORE >= 40
void CamSlotTunerInfoInit(void);

NDS_STATUS CamSetSlotState(USHORT slot_id, BOOLEAN state);
NDS_STATUS CamGetSlotState(USHORT slot_id, BOOLEAN *pstate);

CAM_CA_STATE GetCamState(void); 


NDS_STATUS CamGetFreeSlots(USHORT *num_slots,USHORT *slot_id);

NDS_STATUS CamRouting(TAG connection);
NDS_STATUS CamUnRouting(TAG connection);
BOOLEAN IsSlotRouted(USHORT slot_id);
#endif /* CORE>=40 */

/*******************************************************************************
 *
 *  Function Name : CamInit
 *  Description   : Initialise core cam.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE on success FALSE otherwise.
 *    
 ******************************************************************************/
HDI_STATUS CamInit(void);
/*******************************************************************************
 *
 *  Function Name : CamCaInit
 *  Description   : Initialise the cam ca structures.
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : OK on success NOT_OK otherwise.
 *    
 ******************************************************************************/
HDI_STATUS CamCaInit(void);
/*****************************************************************************/
/* extern statements - data - should be empty                                */
/*****************************************************************************/

#endif /* DVBCI_CA */
