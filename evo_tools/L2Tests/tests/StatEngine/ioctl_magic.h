/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Stub ioctl_magic.h for StatEngine L2 tests.
 * Defines CDI IOCTL macros mapped to Linux sys/ioctl.h macros.
 */
#ifndef STATENGINE_IOCTL_MAGIC_H
#define STATENGINE_IOCTL_MAGIC_H

#include <sys/ioctl.h>
#include <errno.h>

/* Magic numbers per chapter */
#define CDI_LNB_ID      ('A')
#define CDI_FE_ID       ('B')
#define CDI_DEMUX_ID    ('C')
#define CDI_SECSCRAM_ID ('D')
#define CDI_DECODERS_ID ('E')
#define CDI_AUDPOPRO_ID ('F')
#define CDI_CLOCK_ID    ('G')
#define CDI_SCREADER_ID ('H')
#define CDI_GRAPHICS_ID ('I')
#define CDI_ANAOUTS_ID  ('J')
#define CDI_MEMORY_ID   ('K')
#define CDI_USRINP_ID   ('L')
#define CDI_USROUTP_ID  ('M')
#define CDI_ENVCNTRL_ID ('N')
#define CDI_COMMS_ID    ('O')
#define CDI_DIGIOUTS_ID ('P')
#define CDI_COMINT_ID   ('Q')
#define CDI_ATA_ID      ('R')
#define CDI_AVCHIP_ID   ('S')

/* IOCTL generation macros */
#define NDS_IO(device,id)           _IO(device,id)
#define NDS_IO_I(device,id)         _IOC(_IOC_NONE,(device),(id),sizeof(int))
#define NDS_IOR_I(device,id)        NDS_IO_I(device,id)
#define NDS_IOW_I(device,id)        NDS_IO_I(device,id)
#define NDS_IORW_I(device,id)       NDS_IO_I(device,id)
#define NDS_IOR_T(device,id,type)   _IOR(device,id,type)
#define NDS_IOW_T(device,id,type)   _IOW(device,id,type)
#define NDS_IORW_T(device,id,type)  _IOWR(device,id,type)

/* Aliases used by common_ioctl.h */
#define CDI_IO(device,id)           NDS_IO(device,id)
#define CDI_IOR_I(device,id)        NDS_IOR_I(device,id)
#define CDI_IOW_I(device,id)        NDS_IOW_I(device,id)
#define CDI_IORW_I(device,id)       NDS_IORW_I(device,id)
#define CDI_IOR_T(device,id,type)   NDS_IOR_T(device,id,type)
#define CDI_IOW_T(device,id,type)   NDS_IOW_T(device,id,type)
#define CDI_IORW_T(device,id,type)  NDS_IORW_T(device,id,type)

#endif /* STATENGINE_IOCTL_MAGIC_H */
