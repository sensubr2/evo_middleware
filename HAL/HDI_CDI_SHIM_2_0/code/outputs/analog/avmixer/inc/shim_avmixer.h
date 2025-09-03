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
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_avmixer.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for AVMixer definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/

/*ULive00792212 - [Clone of 692495] - Obsolete AV_MIXER_GET_CAPS IOCTL usage needs to be avoided - v1.66 */

#ifndef SHIM_AV_MIXER_PRIV_H
#define SHIM_AV_MIXER_PRIV_H

/*Device State model*/
/* AV_MIXER_STATE defines AV Mixer devide states */

typedef enum
{
  AV_MIXER_CLOSED,
  AV_MIXER_OPENED
}AV_MIXER_STATE;

/* SHIM_AVMIXER Data structure */
typedef struct SHIM_AVMIXER_s
{
    int                             fd;                                                 /* File descriptor of the AV Mixer to interact with the device */
    char                          name[NDS_MAX_DEV_LENGTH];      /*  Avmixer device name */
    AVMixerCapsEx              capsEx;                                            /*  Capabilities of AV Mixer device */
   AV_MIXER_STATE         av_mixer_state;                         /*  State of AV Mixer device */
} SHIM_AVMIXER_t;


/*AV Mixer Function prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_AVMIXER_Init(void);

HDI_STATUS SHIM_AVMIXER_Setup(char *devName, SHIM_AVMIXER_t *pAVMixer);

HDI_STATUS SHIM_AVMIXER_DeInit(void);

HDI_STATUS VOEnableAVmixer( int avMixerId,
		int enable
		);

#endif /* SHIM_AV_MIXER_PRIV_H */


