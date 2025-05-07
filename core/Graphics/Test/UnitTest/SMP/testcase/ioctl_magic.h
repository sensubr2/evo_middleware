#ifndef _IOCTL_MAGIC_H_
#define _IOCTL_MAGIC_H_

#define ECARDREMOVED       (0x01U)
#define ECARDNOTRESPONDING (0x02U)
#define EMODULEREMOVED     (0x03U)

#define CDI_LNB_ID       (0x80U)
#define CDI_FE_ID        (0x81U)
#define CDI_DEMUX_ID     (0x82U)
#define CDI_SECSCRAM_ID  (0x83U)
#define CDI_DECODERS_ID  (0x84U)
#define CDI_AUDPOPRO_ID  (0x85U)
#define CDI_CLOCK_ID     (0x86U)
#define CDI_SCREADER_ID  (0x87U)
#define CDI_GRAPHICS_ID  (0x88U)
#define CDI_ANAOUTS_ID   (0x89U)
#define CDI_MEMORY_ID    (0x8AU)
#define CDI_USRINP_ID    (0x8BU)
#define CDI_USROUTP_ID   (0x8CU)
#define CDI_ENVCNTRL_ID  (0x8DU)
#define CDI_COMMS_ID     (0x8EU)
#define CDI_DIGIOUTS_ID  (0x8FU)
#define CDI_RF4CE_ID     (0x90U)


#define CDI_SVP_ID  (0xA0U)
#define CDI_DVBCI_ID  (0xB0U)
#define CDI_BSKYB_ID     (0xC0U)

/* The magic number, per device, used to form ioctl() commands.
   The encoding below is only an example and assumes the int type is 32 bits wide.
   The native operating system encoding should be used if available,
   or the CDI implementer may choose an encoding scheme.
*/
#define IO   (0x00U)
#define IOR  (0x01U)
#define IOW  (0x02U)
#define IORW (0x03U)

/* ioctl() request identifiers (in this case) are represented as the encoding to
   a 32 value such that:
     device     = bits 31 to 24 (guaranteed to be 8 bits long)
     size       = bits 23 to 16 (guaranteed to be 8 bits long)
     direction  = bits 15 to 14 (implementation defined)
     id         = bits 13 to 0  (guaranteed to be 8 bits long)
*/
#define IOCTL_MAGIC(device, id, direction, size) \
        ((((unsigned int)device    & 0xFFU) << 24U) | \
         (((unsigned int)size      & 0xFFU) << 16U) | \
         (((unsigned int)direction & 0x03U) << 14U) | \
          ((unsigned int)id        & 0x3FFU))

/* For test programs ONLY. */
#define IOCTL_MAGIC_DEVICE(ioctl_id) \
    (unsigned int)(((unsigned int)ioctl_id & 0xFF000000U) >> 24U)

#define IOCTL_MAGIC_ID(ioctl_id) \
    (unsigned int)((unsigned int)ioctl_id & 0x000003FFU)

/* ioctl (fd, id) */
#define NDS_IO(device,id)          IOCTL_MAGIC(device, id, IO, 0x0U)

/* ioctl (fd, id, int *) */
#define NDS_IOR_I(device,id)       IOCTL_MAGIC(device, id, IOR,  sizeof(int*))

/* ioctl (fd, id, int) */
#define NDS_IOW_I(device,id)       IOCTL_MAGIC(device, id, IOW,  sizeof(int))

/* ioctl (fd, id, int *) */
#define NDS_IORW_I(device,id)      IOCTL_MAGIC(device, id, IORW, sizeof(int*))

/* ioctl (fd, id, struct *) */
#define NDS_IOR_T(device,id,type)  IOCTL_MAGIC(device, id, IOR,  sizeof(type))

/* ioctl (fd, id, struct *) */
#define NDS_IOW_T(device,id,type)  IOCTL_MAGIC(device, id, IOW,  sizeof(type))

/* ioctl (fd, id, struct *) */
#define NDS_IORW_T(device,id,type) IOCTL_MAGIC(device, id, IORW, sizeof(type))

#endif /* _IOCTL_MAGIC_H_ */
