/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 5
*/

/*
CDI header file for the demux svpcpm channel device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SVPCPMCHANNEL_H__
#define __NDS_CDI_SVPCPMCHANNEL_H__

/* Include the platform-specific IOCTL macros. */
#include <svp_ioctl.h>
#include <cdi_stdint.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Polarity Definitions definitions. */
#define DEMUX_SVPCPMCHANNEL_POLARITY_CLEAR        (0x00U)
#define DEMUX_SVPCPMCHANNEL_POLARITY_EVEN         (0x02U)
#define DEMUX_SVPCPMCHANNEL_POLARITY_ODD          (0x03U)
#define DEMUX_SVPCPMCHANNEL_POLARITY_ALL          (0x04U)
#define DEMUX_SVPCPMCHANNEL_POLARITY_CLEAR_SCB    (0x80U)

/* DemuxSVPCPMChannelWriteKeys structure */
typedef struct DemuxSVPCPMChannelWriteKeys_cdi
{
    uint8_t  keyPolarity;
    size_t   scramblingSettingLength;
    uint8_t  *scramblingSetting;
} DemuxSVPCPMChannelWriteKeys;

/* DemuxSVPCPMChannelForceSCB structure */
typedef struct DemuxSVPCPMChannelForceSCB_cdi
{
    uint8_t  inputKeyPolarity;
    uint8_t  outputKeyPolarity;
} DemuxSVPCPMChannelForceSCB;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCHANNEL_ADD_TPID,
             uint32_t *tpid);
*/
#define DEMUX_SVPCPMCHANNEL_ADD_TPID                 (int)CDI_IOW_T(CDI_SVP_ID, (CDI_DEV_SSCHAN_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPM_SVPCHANNEL_REMOVE_TPID,
             uint32_t *tpid);
*/
#define DEMUX_SVPCPM_SVPCHANNEL_REMOVE_TPID          (int)CDI_IOW_T(CDI_SVP_ID, (CDI_DEV_SSCHAN_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCHANNEL_WRITE_KEYS,
             DemuxSVPCPMChannelWriteKeys *params);
*/
#define DEMUX_SVPCPMCHANNEL_WRITE_KEYS               (int)CDI_IOW_T(CDI_SVP_ID, (CDI_DEV_SSCHAN_BASE+2U), DemuxSVPCPMChannelWriteKeys)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCHANNEL_FORCE_SCB,
             DemuxSVPCPMChannelForceSCB *params);
*/
#define DEMUX_SVPCPMCHANNEL_FORCE_SCB                (int)CDI_IOW_T(CDI_SVP_ID, (CDI_DEV_SSCHAN_BASE+3U), DemuxSVPCPMChannelForceSCB)

/* int ioctl(int fd,
             int request == DEMUX_SVPCPMCHANNEL_CANCEL_FORCE_SCB);
*/
#define DEMUX_SVPCPMCHANNEL_CANCEL_FORCE_SCB         (int)CDI_IO(CDI_SVP_ID, (CDI_DEV_SSCHAN_BASE+4U))

#endif
/* End of File. */
