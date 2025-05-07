/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              :  Network File Playback
*  Task/Module Name          :  Service Monitor
*  File Name                 :  private_data.h
*  Author                    :  Rohit Ballurgi
*  Originated                :  20/04/2011
*
*  Description               :  Contains datatypes used for network file PMT 
*                               playback
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author: 
*
******************************************************************************/
#ifndef _PRIVATE_DATA_H_
#define _PRIVATE_DATA_H_

/* Maximum number of callbacks to be registered */ 
#define MAX_NUM_NWF_PLBK_ST_CLBCK_FNS 8

#ifndef INVALID_PMT_VERSION
#define INVALID_PMT_VERSION (0xFF)
#endif /* !INVALID_PMT_VERSION*/

#ifdef ENABLE_IP_ABR_SCRAMBLED

#define MAX_ECM_TABLE_SIZE    (1024)
#define PRIMARY_ECM_FLAG      (0x01) /*flag used to identufy the primary ECM buffer*/
#define SECONDARY_ECM_FLAG    (0X02)/*flag used to identify the secondary ECM buffer*/

typedef struct _ECM_DATA_
{
	UBYTE primary[MAX_ECM_TABLE_SIZE];
	UBYTE secondary[MAX_ECM_TABLE_SIZE];
	UBYTE ecm_used_mask;
}ECM_DATA;

#endif /*ENABLE_IP_ABR_SCRAMBLED*/

/* Network File Playback sub table handle */
typedef struct nwf_plbk_st_handle
{
    ULONG id;
    void (*FnSTAvailable)(TAG);
    XCONNECTION xconnection;
    USHORT table_id_extension;
}NWF_PLBK_ST_HANDLE;


/* PMT playback control for Network File Playback(of type ABR and NonTS) */
typedef struct pmt_nwf_plbk_ctrl
{
    void *primary_pmt_tag;          /* Holds a tag to the pmt that the SVM will use */
    void *secondary_pmt_tag;        /* Holds a tag to a secondary newer pmt, this will replace the primary_pmt when the SVM unlocks it */
    XCONNECTION xconnection;        /* X-Connection of this PMT */
    USHORT locked;                  /* if zero, pmt not in use  */
    UBYTE pmt_version;              /* To check Version change in saved PMTs from playback file */
    UBYTE is_pmt_updated;           /* Becomes TRUE if new pmt is updated */
    UBYTE is_codec_change_detected; /* Becomes TRUE if new DASH period has codec change */
    USHORT service_id;
    NWF_PLBK_ST_HANDLE *nwf_sub_table_handle[MAX_NUM_NWF_PLBK_ST_CLBCK_FNS];
}PMT_NWF_PLBK_CTRL;


/* Function Prototypes */

/****************************************************************
 *
 *  Function Name : FindNwfPlbkCtrl
 *  Description   : Search abr pmt control structure for the
 *                  xconnection passed as the parameter
 *
 *  Parameters    : XCONNECTION xconnection
 *  Changes       : none
 *  Returns       : PMT_PLAYBACK_CONTROL: a pointer to pmt control
 *                  for the given xconnection
 *
 *****************************************************************/
PMT_NWF_PLBK_CTRL *FindNwfPlbkCtrl(XCONNECTION xconnection);

/****************************************************************
 *
 *  Function Name : IsNWFilePbkPMTUpdated
 *  Description   : Check whether the xconnection is of type XCONNTYPE_NETWORK_FILE_PLAYBACK
 *                  and the pmt version is changed.
 *
 *  Parameters    : XCONNECTION xconnection
 *  Changes       : none
 *  Returns       : true if pmt version is changed for nw file playback, false otherwise.
 *
 *****************************************************************/

BOOLEAN IsNWFilePbkPMTUpdated(XCONNECTION xconnection);

/****************************************************************
 *
 *  Function Name : ResetNWFilePbkPMTUpdatedFlag.
 *  Description   : Reset the pmt updated flag on NW file playback control.
 *
 *  Parameters    : XCONNECTION xconnection.
 *  Changes       : None.
 *  Returns       : None.
 *
 *****************************************************************/

void ResetNWFilePbkPMTUpdatedFlag(XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : IsNWFilePlaybackCodecChangeDetected
 *  Description   : Check whether codec change is detected or not for the xcon.
 *
 *  Parameters    : XCONNECTION xconnection, USHORT es_pid.
 *  Changes       : Return codec change flag if success. FALSE otherwise.
 *  Returns       : none
 *
 ******************************************************************************/

BOOLEAN IsNWFilePlaybackCodecChangeDetected(XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : IsNWFilePlaybackCodecChangeOnEs
 *  Description   : Check whether codec change is detected or not for the xcon and the pid given.
 *
 *  Parameters    : XCONNECTION xconnection, USHORT es_pid.
 *  Changes       : Return codec change flag if success. FALSE otherwise.
 *  Returns       : none
 *
 ******************************************************************************/

BOOLEAN IsNWFilePlaybackCodecChangeOnEs(XCONNECTION xconnection, USHORT es_pid);

/*******************************************************************************
 *
 *  Function Name : UpdateNWFilePlaybackCodecChangeFlag
 *  Description   : Update codec change flag to true/false for the given xconnection.
 *
 *  Parameters    : XCONNECTION xconnection, USHORT es_pid.
 *  Changes       : Return codec change flag if success. FALSE otherwise.
 *  Returns       : none
 *
 ******************************************************************************/

void UpdateNWFilePlaybackCodecChangeFlag(XCONNECTION xconnection, BOOLEAN flag);


#endif /* !_PRIVATE_DATA_H_ */
