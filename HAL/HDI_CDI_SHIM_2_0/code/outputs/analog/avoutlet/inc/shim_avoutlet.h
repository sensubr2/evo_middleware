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
 *  File Name           :  shim_avoutlet.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for AV Outlets definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/


#ifndef SHIM_AVOUTLET_H
#define SHIM_AVOUTLET_H

/*Device State model*/
/* AV_OUTLET_STATE defines the Cinch device states*/

typedef enum
{
  AV_OUTLET_CLOSED,
  AV_OUTLET_OPENED
}AV_OUTLET_STATE;

/*SHIM_CINCH_TYPE defines the available  */
typedef enum _shim_cinch_type
{
		CVBS_CINCH=0,
		YUV_CINCH=1,
		SVIDEO_CINCH=2,
		STEREO_CINCH=3,
		MAX_CINCH
}SHIM_CINCH_TYPE;

/* SHIM_CINCH device data structure */
  typedef struct SHIM_CINCH_s
  {
    int                                      fd;                                                /* file descriptor of the cinch device  */
    char                                   name[NDS_MAX_DEV_LENGTH];     /* name of the cinch device  */
    SHIM_CINCH_TYPE              cinch_type;                                /* Type of cinch like YUV,CVBS and S-video */
    AV_OUTLET_STATE              cinch_state;                                 /* state of the cinch device */

}SHIM_CINCH_t;

/* Macro to identfy whether Cinch is valid */

#define IS_VALID_CINCH(x) ( x >= 0  && x < MAX_CINCH)

/* AV Outlet  Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_CVBS_Cinch_Init(void);

 HDI_STATUS SHIM_YUV_Cinch_Init(void);

 HDI_STATUS SHIM_SVIDEO_Cinch_Init(void);

 HDI_STATUS SHIM_CVBS_Cinch_Open(void);

 HDI_STATUS SHIM_YUV_Cinch_Open(void);

 HDI_STATUS SHIM_SVIDEO_Cinch_Open(void);
 
 HDI_STATUS SHIM_CVBS_Cinch_Close(void);

 HDI_STATUS SHIM_YUV_Cinch_Close(void);

 HDI_STATUS SHIM_SVIDEO_Cinch_Close(void);

#ifdef STEREO_AUDIO_CINCH_SUPPORTED

HDI_STATUS SHIM_STEREO_Cinch_Init(void);
HDI_STATUS SHIM_STEREO_Cinch_Open(void);
HDI_STATUS SHIM_STEREO_Cinch_Close(void);

#endif /* STEREO_AUDIO_CINCH_SUPPORTED */

HDI_STATUS SHIM_AVOUTLET_Open( char *devName,
		int *pFd
		);

HDI_STATUS SHIM_AVOUTLET_Close(int *pFd);

#endif /*SHIM_AVOUTLET_H */


