/*****************************************************************************
*  Copyright (c) 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CMA
*  Task/Module Name    : CDI
*  File Name           : ioctl_magic.h
*  Author              : James Wilson
*  Originated          :
*
*  Description         : CDI ioctl magic definitions for Sentrex
*                      :
*
******************************************************************************/

#ifndef _IOCTL_MAGIC_H_
#define _IOCTL_MAGIC_H_

//#include "ioctl_win32.h"


/* The magic number, one per spec chapter, used to form IOCTL commands */

#define CDI_LNB_ID				( 1)
#define CDI_FE_ID				( 2)
#define CDI_DEMUX_ID			( 3)
#define CDI_SECSCRAM_ID			( 4)
#define CDI_DECODERS_ID			( 5)
#define CDI_AUDPOPRO_ID			( 6)
#define CDI_CLOCK_ID			( 7)
#define CDI_SCREADER_ID			( 8)
#define CDI_GRAPHICS_ID			( 9)
#define CDI_ANAOUTS_ID			(10)
#define CDI_MEMORY_ID			(11)
#define CDI_USRINP_ID			(12)
#define CDI_USROUTP_ID			(13)
#define CDI_ENVCNTRL_ID			(14)
#define CDI_COMMS_ID			(15)
#define CDI_DIGIOUTS_ID			(16)
#define CDI_COMINT_ID			(17)
#define CDI_ATA_ID				(18)


/* These are specific to the STBS implementation; not part of CDI */

#define CDI_STBS_ID				(128)

//#define CDI_DEV_FLASH_BASE      (0xF0)
#define DeviceInstance uint32_t 

/* The definitions of the NDS IOCTL macros. */

#define NDS_MAKE_ID(device, id)	((((unsigned char)(device)) << 8) | ((unsigned char)(id)))

/* ioctl (fd, id) */
#define NDS_IO(device,id) MK_IOCTL_INT_ARG(NDS_MAKE_ID(device, id))

/* ioctl (fd, id, int *) */
#define NDS_IOR_I(device,id) MK_IOCTL_STRUCT_ARG_OUT(NDS_MAKE_ID(device, id),int*)

/* ioctl (fd, id, int) */
#define NDS_IOW_I(device,id) MK_IOCTL_INT_ARG(NDS_MAKE_ID(device, id))

/* ioctl (fd, id, int *) */
#define NDS_IORW_I(device,id) MK_IOCTL_STRUCT_ARG_OUT(NDS_MAKE_ID(device, id),int*)

/* ioctl (fd, id, struct *) */
#define NDS_IOR_T(device,id,type) MK_IOCTL_STRUCT_ARG_OUT(NDS_MAKE_ID(device, id),sizeof(type))

/* ioctl (fd, id, struct *) */
#define NDS_IOW_T(device,id,type) MK_IOCTL_STRUCT_ARG_IN(NDS_MAKE_ID(device, id),sizeof(type))

/* ioctl (fd, id, struct *) */
#define NDS_IORW_T(device,id,type) MK_IOCTL_STRUCT_ARG_INOUT(NDS_MAKE_ID(device, id),type)


#endif /* _IOCTL_MAGIC_H_ */
