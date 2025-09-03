/*
 *	Jethead Development
 *		Description:	Define IOCTL id's and creation macros for CDI 2L
 *		Date:			Mar. 7, 2005
 *		Author:			Jason Lynch
 */
#ifndef __IOCTL_MAGIC_H__
#define __IOCTL_MAGIC_H__

#ifdef __KERNEL__
#include <linux/ioctl.h>

/* Define type headers to linux/types when in kernel space */
#define __STDINT_HEADER		"linux/types.h"
#define __SYS_TYPES_HEADER	"linux/types.h"

#else

#include <sys/ioctl.h>

#endif // __KERNEL__

/* Custom errno values */
#define ECARDREMOVED            (EIDRM)      /* Identifier removed */
#define ECARDNOTRESPONDING      (ENOMSG)     /* No message of desired type */

/* Magic numbers per chapter */
#define CDI_LNB_ID				('A')
#define CDI_FE_ID				('B')
#define CDI_DEMUX_ID			('C')
#define CDI_SECSCRAM_ID			('D')
#define CDI_DECODERS_ID			('E')
#define CDI_AUDPOPRO_ID			('F')
#define CDI_CLOCK_ID			('G')
#define CDI_SCREADER_ID			('H')
#define CDI_GRAPHICS_ID			('I')
#define CDI_ANAOUTS_ID			('J')
#define CDI_MEMORY_ID			('K')
#define CDI_USRINP_ID			('L')
#define CDI_USROUTP_ID			('M')
#define CDI_ENVCNTRL_ID			('N')
#define CDI_COMMS_ID			('O')
#define CDI_DIGIOUTS_ID			('P')
#define CDI_COMINT_ID			('Q')
#define CDI_ATA_ID				('R')
#define CDI_AVCHIP_ID			('S')


/*
 *	Declare IOCTL generation macros.
 */
#ifndef _IO
#error _IO not defined.
#endif 

#ifndef _IOR
#error _IOR not defined.
#endif 

#ifndef _IOW
#error _IOW not defined.
#endif 

#ifndef _IOWR
#error _IOWR not defined.
#endif 

#ifndef _IOR
#error _IOR not defined.
#endif 
 
/* ioctl(fd, id) */
#define NDS_IO(device,id)				_IO(device,id)

#define NDS_IO_I(device,id)				_IOC(_IOC_NONE,(device),(id),sizeof(int))

/* ioctl(fd, id, int*) */
#define NDS_IOR_I(device,id)			NDS_IO_I(device,id)

/* ioctl(fd, id, int) */
#define NDS_IOW_I(device,id)			NDS_IO_I(device,id)

/* ioctl(fd, id, int*) */
#define NDS_IORW_I(device,id)			NDS_IO_I(device,id)

/* ioctl(fd, id, struct*) */
#define NDS_IOR_T(device,id,type)		_IOR(device,id,type)

/* ioctl(fd, id, struct*) */
#define NDS_IOW_T(device,id,type)		_IOW(device,id,type)

/* ioctl(fd, id, struct*) */
#define NDS_IORW_T(device,id,type)		_IOWR(device,id,type)

#endif // __IOCTL_MAGIC_H__
/* End of File. */

