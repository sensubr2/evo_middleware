/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : DLD
*  File Name        : NDLDFDCA.C
*  Author           : Paul Gallienne
*  Originated       :
*
*  Description      : FDCA packing/unpacking
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   prathimak  $$Date:   Jul 31 2007 15:28:22  $
*
******************************************************************************/

/* ANSI includes */
#include <stdint.h>
#include <string.h>

#ifdef DEBUG
#include "assert.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdifront.h"


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apinvram.h"
#include "apiinit.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "nvmcore.h"
#include "dvb.h"
#include "core_cfg.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#include "coredbg.h"

/* Intramodule includes */
#include "ndldcrc.h"
#include "ndldend.h"
#include "ndldfdca.h"
#include "dldcore.h"
#ifndef HYBRID_FDCA_USED
#include "ndldtask.h"
#endif

/* Static variable used to avoid frequent read of actual physical device */
static BOOLEAN f_read_fdca = TRUE;
static DLD_FDCA f_current_fdca;

/* Function prototypes */
static void BytesToDeliveryDesc(UBYTE *ptr_fdca, DLD_DELIVERY_DESC *dld_delivery, USHORT *bytes);
static void DeliveryDescToBytes(DLD_DELIVERY_DESC *dld_delivery, UBYTE *ptr_fdca, USHORT *bytes);
static void TFTPDescToBytes(DLD_TFTP_DELIVERY *tftp, UBYTE *ptr_fdca, USHORT *bytes_read);
static void BytesToTFTPDesc(DLD_TFTP_DELIVERY *tftp, UBYTE *ptr_fdca, USHORT *bytes_read);

#ifdef HYBRID_FDCA_USED
extern UBYTE f_hybrid_fdca_combination;
#endif /* HYBRID_FDCA_USED */

#ifdef FDCA_32
/*
**    -------------------------------------------
**    FDCA Field                    No. of Bytes
**    -------------------------------------------
**    activation_byte                   1
**    reserved1                         1
**    sw_upgrade_version                2
**    lnb + delivery                    20
**    video_std_625                     1
**    video_std_525                     1
**    channel_mode                      1
**    channel_number                    1
**    crc                               4
**    -------------------------------------------
**    Total                             32
**    -------------------------------------------
*/

/***************************************************************************
Function Name  : BytesToFdca
Description    : Converts series of byte to DLD_FDCA structure as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *ptr_fdca - Pointer to a FDCA byte array.
    (OUT): *dld_fdca - Pointer to a DLD_FDCA structure to be filled.
    (OUT): *bytes_used - Number of bytes read.
Global Effects :
Returns        : None
****************************************************************************/
void BytesToFdca(UBYTE *ptr_fdca, DLD_FDCA *dld_fdca, USHORT *bytes_used)
{
    UBYTE pol_mode;
    UBYTE invert;
    USHORT bytes = 0;
    UBYTE i;

    *bytes_used = 0;

    /* Normal FDCA block */

    dld_fdca->activation_byte_loader1 = ptr_fdca[bytes++];
    bytes++; /* Skip reserved */

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->sw_upgrade_version_loader1);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo1);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo2);
    bytes += 2;

    invert = ptr_fdca[bytes++];
    dld_fdca->lnb.invert = (BOOLEAN)invert;

    pol_mode = ptr_fdca[bytes++];
    dld_fdca->lnb.polarisation_mode = (POLARISATION_MODES)pol_mode;

    dld_fdca->delivery.tag = ptr_fdca[bytes++];

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    { /* TERRESTRIAL */
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.terrestrial.frequency);
        bytes += 4;

        /*Set DVB fields*/
        dld_fdca->delivery.network.terrestrial.bandwidth = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.constellation = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.hierarchy_info = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.code_rate_hi = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.code_rate_lo = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.guard_interval = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.transmission_mode = ptr_fdca[bytes++];

        /*Initialise DVB 'other freq flags' which is not stored in FDCA*/
        dld_fdca->delivery.network.terrestrial.other_frequency_flag = 0;

        bytes += 2; /*skip reserved*/
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_CABLE)
    { /* CABLE */
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.cable.frequency);
        bytes += 4;

        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.cable.symbol_rate);
        bytes += 4;

        dld_fdca->delivery.network.cable.modulation = ptr_fdca[bytes++];
        dld_fdca->delivery.network.cable.FEC_inner = ptr_fdca[bytes++];
        dld_fdca->delivery.network.cable.FEC_outer = ptr_fdca[bytes++];

        bytes +=2;/*skip reserved*/
    }
    else /* SATELLITE */
    {
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.satellite.frequency);
        bytes += 4;
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.satellite.symbol_rate);
        bytes += 4;

        dld_fdca->delivery.network.satellite.modulation = ptr_fdca[bytes++];
        dld_fdca->delivery.network.satellite.FEC_inner = ptr_fdca[bytes++];
        dld_fdca->delivery.network.satellite.polarisation = ptr_fdca[bytes++];

        bytes += 2; /* skip sat reserved */
    }

    dld_fdca->video_std_625 = ptr_fdca[bytes++];
    dld_fdca->video_std_525 = ptr_fdca[bytes++];
    dld_fdca->channel_mode = (CHANNEL_MODE)ptr_fdca[bytes++];
    dld_fdca->channel_number = ptr_fdca[bytes++];

    GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           ptr_fdca[bytes+2], ptr_fdca[bytes+3], &dld_fdca->crc);
    bytes += 4;

    *bytes_used = bytes;
}

/***************************************************************************
Function Name  : FdcaToBytes
Description    : Converts DLD_FDCA structure into a series of bytes as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *dld_fdca - Pointer to DLD_FDCA structure.
    (OUT): *ptr_fdca - Pointer to byte array, which will filled as per FDCA structure.
    (OUT): *bytes_used - Number of bytes written in byte array.
Global Effects :
Returns        : None.
****************************************************************************/
void FdcaToBytes(DLD_FDCA *dld_fdca, UBYTE *ptr_fdca, USHORT *bytes_used)
{
    USHORT bytes = 0;
    uint32_t crc;
    UBYTE i;

    *bytes_used = 0;

    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader1;
    ptr_fdca[bytes++] = dld_fdca->reserved1;

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->lnb.lo1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->lnb.lo2, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.invert;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.polarisation_mode;
    ptr_fdca[bytes++] = dld_fdca->delivery.tag;

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    { /* TERRESTRIAL */

        PutUlongIntoFourUbytes(dld_fdca->delivery.network.terrestrial.frequency,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.bandwidth;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.constellation;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.hierarchy_info;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.code_rate_hi;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.code_rate_lo;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.guard_interval;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.transmission_mode;
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip dttv reserved */
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip dttv reserved */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_CABLE)
    { /* CABLE */
        PutUlongIntoFourUbytes(dld_fdca->delivery.network.cable.frequency,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        PutUlongIntoFourUbytes(dld_fdca->delivery.network.cable.symbol_rate,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        ptr_fdca[bytes++] = dld_fdca->delivery.network.cable.modulation;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.cable.FEC_inner;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.cable.FEC_outer;
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip cable reserved */
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip cable reserved */
    }
    else /* SATELLITE */
    {
        PutUlongIntoFourUbytes(dld_fdca->delivery.network.satellite.frequency,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        PutUlongIntoFourUbytes(dld_fdca->delivery.network.satellite.symbol_rate,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        ptr_fdca[bytes++] = dld_fdca->delivery.network.satellite.modulation;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.satellite.FEC_inner;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.satellite.polarisation;
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip sat reserved */
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip sat reserved */
    }

    ptr_fdca[bytes++] = dld_fdca->video_std_625;
    ptr_fdca[bytes++] = dld_fdca->video_std_525;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->channel_mode;
    ptr_fdca[bytes++] = dld_fdca->channel_number;

    CalculateCrc((UBYTE*)&ptr_fdca[0], (uint32_t)NVM_FDCA_LENGTH-4, &crc);

    PutUlongIntoFourUbytes(crc, &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                           &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
    bytes += 4;

    *bytes_used = bytes;

}
#endif /* FDCA_32 */

#ifdef FDCA_64

/*
** As per STA 7950 - Issue 9
**    -------------------------------------------
**    FDCA Field                    No. of Bytes
**    -------------------------------------------
**    activation_byte                   1
**    reserved1                         1
**    sw_upgrade_version                2
**    lnb + delivery                    20
**    video_std_625                     1
**    video_std_525                     1
**    channel_mode                      1
**    channel_number                    1
**    diseqc_str                        16
**    reserved2                         16
**    crc                               4
**    -------------------------------------------
**    Total                             64
**    -------------------------------------------
*/

/***************************************************************************
Function Name  : BytesToFdca
Description    : Converts series of byte to DLD_FDCA structure as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *ptr_fdca - Pointer to a FDCA byte array.
    (OUT): *dld_fdca - Pointer to a DLD_FDCA structure to be filled.
    (OUT): *bytes_used - Number of bytes read.
Global Effects :
Returns        : None
****************************************************************************/
void BytesToFdca(UBYTE *ptr_fdca, DLD_FDCA *dld_fdca, USHORT *bytes_used)
{
    UBYTE pol_mode;
    UBYTE invert;
    USHORT bytes = 0;
    UBYTE i;

    *bytes_used = 0;

    /* Normal FDCA block */

    dld_fdca->activation_byte_loader1 = ptr_fdca[bytes++];
    bytes++; /* Skip reserved */

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->sw_upgrade_version_loader1);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo1);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo2);
    bytes += 2;

    invert = ptr_fdca[bytes++];
    dld_fdca->lnb.invert = (BOOLEAN)invert;

    pol_mode = ptr_fdca[bytes++];
    dld_fdca->lnb.polarisation_mode = (POLARISATION_MODES)pol_mode;

    dld_fdca->delivery.tag = ptr_fdca[bytes++];

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    { /* TERRESTRIAL */
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.terrestrial.frequency);
        bytes += 4;

        /*Set DVB fields*/
        dld_fdca->delivery.network.terrestrial.bandwidth = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.constellation = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.hierarchy_info = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.code_rate_hi = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.code_rate_lo = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.guard_interval = ptr_fdca[bytes++];
        dld_fdca->delivery.network.terrestrial.transmission_mode = ptr_fdca[bytes++];

        /*Initialise DVB 'other freq flags' which is not stored in FDCA*/
        dld_fdca->delivery.network.terrestrial.other_frequency_flag = 0;

        bytes += 2; /*skip reserved*/
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_CABLE)
    { /* CABLE */
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.cable.frequency);
        bytes += 4;

        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.cable.symbol_rate);
        bytes += 4;

        dld_fdca->delivery.network.cable.modulation = ptr_fdca[bytes++];
        dld_fdca->delivery.network.cable.FEC_inner = ptr_fdca[bytes++];
        dld_fdca->delivery.network.cable.FEC_outer = ptr_fdca[bytes++];

        bytes +=2;/*skip reserved*/
    }
    else /* SATELLITE */
    {
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.satellite.frequency);
        bytes += 4;
        GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                               ptr_fdca[bytes+2], ptr_fdca[bytes+3],
                               &dld_fdca->delivery.network.satellite.symbol_rate);
        bytes += 4;

        dld_fdca->delivery.network.satellite.modulation = ptr_fdca[bytes++];
        dld_fdca->delivery.network.satellite.FEC_inner = ptr_fdca[bytes++];
        dld_fdca->delivery.network.satellite.polarisation = ptr_fdca[bytes++];

        bytes += 2; /* skip sat reserved */
    }

    dld_fdca->video_std_625 = ptr_fdca[bytes++];
    dld_fdca->video_std_525 = ptr_fdca[bytes++];
    dld_fdca->channel_mode = (CHANNEL_MODE)ptr_fdca[bytes++];
    dld_fdca->channel_number = ptr_fdca[bytes++];

    /* Update DiSEqC bytes */
    for (i = 0; i < 32; ++i)
    {
        dld_fdca->diseqc_str[i] = ptr_fdca[bytes++];
    }

    GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           ptr_fdca[bytes+2], ptr_fdca[bytes+3], &dld_fdca->crc);
    bytes += 4;

    *bytes_used = bytes;
}

/***************************************************************************
Function Name  : FdcaToBytes
Description    : Converts DLD_FDCA structure into a series of bytes as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *dld_fdca - Pointer to DLD_FDCA structure.
    (OUT): *ptr_fdca - Pointer to byte array, which will filled as per FDCA structure.
    (OUT): *bytes_used - Number of bytes written in byte array.
Global Effects :
Returns        : None.
****************************************************************************/
void FdcaToBytes(DLD_FDCA *dld_fdca, UBYTE *ptr_fdca, USHORT *bytes_used)
{
    USHORT bytes = 0;
    uint32_t crc;
    UBYTE i;

    *bytes_used = 0;

    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader1;
    ptr_fdca[bytes++] = dld_fdca->reserved1;

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->lnb.lo1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->lnb.lo2, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.invert;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.polarisation_mode;
    ptr_fdca[bytes++] = dld_fdca->delivery.tag;

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    { /* TERRESTRIAL */

        PutUlongIntoFourUbytes(dld_fdca->delivery.network.terrestrial.frequency,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.bandwidth;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.constellation;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.hierarchy_info;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.code_rate_hi;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.code_rate_lo;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.guard_interval;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.terrestrial.transmission_mode;
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip dttv reserved */
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip dttv reserved */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_CABLE)
    { /* CABLE */
        PutUlongIntoFourUbytes(dld_fdca->delivery.network.cable.frequency,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        PutUlongIntoFourUbytes(dld_fdca->delivery.network.cable.symbol_rate,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        ptr_fdca[bytes++] = dld_fdca->delivery.network.cable.modulation;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.cable.FEC_inner;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.cable.FEC_outer;
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip cable reserved */
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip cable reserved */
    }
    else /* SATELLITE */
    {
        PutUlongIntoFourUbytes(dld_fdca->delivery.network.satellite.frequency,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        PutUlongIntoFourUbytes(dld_fdca->delivery.network.satellite.symbol_rate,
                               &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                               &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
        bytes += 4;

        ptr_fdca[bytes++] = dld_fdca->delivery.network.satellite.modulation;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.satellite.FEC_inner;
        ptr_fdca[bytes++] = dld_fdca->delivery.network.satellite.polarisation;
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip sat reserved */
        ptr_fdca[bytes++] = DEFAULT_FDCA_BYTE; /* skip sat reserved */
    }

    ptr_fdca[bytes++] = dld_fdca->video_std_625;
    ptr_fdca[bytes++] = dld_fdca->video_std_525;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->channel_mode;
    ptr_fdca[bytes++] = dld_fdca->channel_number;

    /* Update DiSEqC bytes */
    for (i = 0; i < 32; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->diseqc_str[i];
    }

    CalculateCrc((UBYTE*)&ptr_fdca[0], (uint32_t)NVM_FDCA_LENGTH-4, &crc);

    PutUlongIntoFourUbytes(crc, &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                           &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
    bytes += 4;

    *bytes_used = bytes;
}
#endif /* FDCA_64 */

#ifdef FDCA_256

/*
** As per STA 7950 - Issue 10
**    -------------------------------------------
**    FDCA Field                    No. of Bytes
**    -------------------------------------------
**    version_number                    1
**    activation_byte_loader1           1
**    activation_byte_loader2           1
**    reserved1                         1
**    region_id                         2
**    sys_op_mode                       1
**    sw_upgrade_version_loader1        2
**    sw_upgrade_version_loader2        2
**    lnb + delivery                    104
**    video_std                         1
**    channel_mode                      1
**    channel_number                    1
**    av_port                           1
**    horz_resolution                   2
**    vert_resolution                   2
**    scan_rate                         2
**    scan_mode                         1
**    diseqc_mode                       1
**    diseqc_str                        32
**    reserved2                         93
**    crc                               4
**    -------------------------------------------
**    Total                             256
**    -------------------------------------------
*/

/***************************************************************************
Function Name  : BytesToDeliveryDesc
Description    : Converts series of byte to DLD_DELIVERY_DESC structure as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
                (IN) : *ptr_fdca - Pointer to a FDCA byte array.
                (OUT): *dld_delivery - Pointer to a DLD_DELIVERY_DESC structure to be filled.
                (OUT): *bytes - Number of bytes read.
Returns        : None
****************************************************************************/
static void BytesToDeliveryDesc(UBYTE *ptr_fdca, DLD_DELIVERY_DESC *dld_delivery, USHORT *bytes)
{
    UBYTE i;
    
    if (dld_delivery->tag == FD_DELIVERY_TAG_TERRESTRIAL)
    { /* TERRESTRIAL */

        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.terrestrial.frequency);
        (*bytes) += 4;

        /* Set DVB fields */
        dld_delivery->network.terrestrial.bandwidth = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.constellation = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.hierarchy_info = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.code_rate_hi = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.code_rate_lo = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.guard_interval = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.transmission_mode = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.other_frequency_flag = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.modulation_system = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.plp_id = ptr_fdca[(*bytes)++];
        dld_delivery->network.terrestrial.signalling_format = ptr_fdca[(*bytes)++];
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_CABLE)
    { /* CABLE */

        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.cable.frequency);
        (*bytes) += 4;

        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.cable.symbol_rate);
        (*bytes) += 4;

        dld_delivery->network.cable.modulation = ptr_fdca[(*bytes)++];
        dld_delivery->network.cable.FEC_inner = ptr_fdca[(*bytes)++];
        dld_delivery->network.cable.FEC_outer = ptr_fdca[(*bytes)++];
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_IP_MULTICAST)
    {

        /*  Read  delivery network field for  IP mulitcast  download*/
        dld_delivery->network.ip.multicast_delivery.ip_address_type = ptr_fdca[(*bytes)++];

        if(dld_delivery->network.ip.multicast_delivery.ip_address_type == 0)
        {
            /* Skip 12 bytes for compatibilty with IPv6 */
            (*bytes) += IPV4_PADDING_BYTES;

            /* Copy the Multicast IPv4 address */
            for(i = 0; i < 4; i++)
            {
                dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[i] = ptr_fdca[(*bytes)++];
            }

            /* Skip 12 bytes for compatibilty with IPv6 */
            (*bytes) += IPV4_PADDING_BYTES;

            /* Copy the Source IPv4 address */
            for(i = 0; i < 4; i++)
            {
                dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address[i] = ptr_fdca[(*bytes)++];
            }
        }
        else
        {
            /* Copy the Multicast IPv6 address */
            for(i = 0; i < 16; i++)
            {
                dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address[i] = ptr_fdca[(*bytes)++];
            }
            /* Copy the Source IPv6 address */
            for(i = 0; i < 16; i++)
            {
                dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v6_address[i] = ptr_fdca[(*bytes)++];
            }
        }

        GetUshortFromTwoUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes) + 1], &dld_delivery->network.ip.multicast_delivery.port_no);
        (*bytes) += 2;

        /* Timeout */
        dld_delivery->network.ip.multicast_delivery.download_time_out = ptr_fdca[(*bytes)++];
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_IPTV)
    {
        /*  Read  delivery network field for  IP mulitcast  download*/
        dld_delivery->network.ip.multicast_delivery.ip_address_type = ptr_fdca[(*bytes)++];

        if(dld_delivery->network.ip.multicast_delivery.ip_address_type == 0)
        {
            /* Skip 12 bytes for compatibilty with IPv6 */
            (*bytes) += IPV4_PADDING_BYTES;

            /* Copy the Multicast IPv4 address */
            for(i = 0; i < 4; i++)
            {
                dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[i] = ptr_fdca[(*bytes)++];
            }
            /* Skip 12 bytes for compatibilty with IPv6 */
            (*bytes) += IPV4_PADDING_BYTES;

            /* Copy the Source IPv4 address */
            for(i = 0; i < 4; i++)
            {
                dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address[i] = ptr_fdca[(*bytes)++];
            }
        }
        else
        {
            /* Copy the Multicast IPv6 address */
            for(i = 0; i < 16; i++)
            {
                dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address[i] = ptr_fdca[(*bytes)++];
            }
            /* Copy the Source IPv6 address */
            for(i = 0; i < 16; i++)
            {
                dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v6_address[i] = ptr_fdca[(*bytes)++];
            }
        }

        GetUshortFromTwoUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes) + 1], &dld_delivery->network.ip.multicast_delivery.port_no);
        (*bytes) += 2;

        /* Timeout */
        dld_delivery->network.ip.multicast_delivery.download_time_out = ptr_fdca[(*bytes)++];

        /* Fill TFTP delivery structure fron ptr_fdca array */
        BytesToTFTPDesc(&(dld_delivery->network.ip.tftp_delivery), ptr_fdca, bytes);
    }
#ifndef HYBRID_FDCA_USED
    else if (dld_delivery->tag == FD_DELIVERY_TAG_IMLM)
    {  /* Satellite Mobile Tuning Extensions */
        dld_delivery->tag = FD_DELIVERY_TAG_SATELLITE;
        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.satellite.frequency);
        (*bytes) += 4;

        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.satellite.symbol_rate);
        (*bytes) += 4;

        /* Modulation system */
        dld_delivery->network.satellite.modulation = ptr_fdca[(*bytes)++];

        /* Code Rate */
        dld_delivery->network.satellite.FEC_inner = ptr_fdca[(*bytes)++];

        dld_delivery->network.satellite.polarisation = ptr_fdca[(*bytes)++];

        GetUshortFromTwoUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1], &dld_delivery->network.satellite.orbital_position);
        (*bytes) += 2;

        dld_delivery->network.satellite.west_east_flag = ptr_fdca[(*bytes)++];

        if (ptr_fdca[(*bytes)++] == FD_BPSK_NON_INVERTED)
        {
            dld_delivery->network.satellite.modulation = BPSK_TYPE_1;
        }
        else
        {
            dld_delivery->network.satellite.modulation = BPSK_TYPE_2;
        }
    }
#endif /* !HYBRID_FDCA_USED */
    else if (dld_delivery->tag == FD_DELIVERY_TAG_TFTP)
    {
        BytesToTFTPDesc(&(dld_delivery->network.tftp), ptr_fdca, bytes);
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_SATELLITE) /* Satellite DVB-S or DVB-S2 *//* SATELLITE */
    {

        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.satellite.frequency);
        (*bytes) += 4;

        GetUlongFromFourUbytes(ptr_fdca[(*bytes)], ptr_fdca[(*bytes)+1],
                               ptr_fdca[(*bytes)+2], ptr_fdca[(*bytes)+3],
                               &dld_delivery->network.satellite.symbol_rate);
        (*bytes) += 4;

        /* |     0    1     |        2         |  3    4  |  5  6  7 | */
        /* | modulation_type| modulation_system| roll_off | others   | */
        /* Modulation system */
        dld_delivery->network.satellite.modulation = (( ptr_fdca[(*bytes)++] ) << 2 );

        if( GET_MODULATION_SYSTEM( dld_delivery->network.satellite.modulation ) == DVB_SYSTEM_DVB_S2 )
        {
            /* Check for Modulation type */
            switch(ptr_fdca[(*bytes)])
            {
                case FD_QPSK:
                    dld_delivery->network.satellite.modulation |= ptr_fdca[(*bytes)];
                    break;

                case FD_SAT_8PSK:
                    /* Modulation BPSK for DVB-S and 8PSK for DVB-S2 */
                    dld_delivery->network.satellite.modulation |= DVB_MODULATION_BPSK;
                    break;
            }
            (*bytes)++;
        }
        else /* DVB-S system */
        {
            dld_delivery->network.satellite.modulation |= ptr_fdca[(*bytes)++];
        }

        /* Roll-off factor */
        if(ptr_fdca[(*bytes)] == DEFAULT_FDCA_BYTE)
        {
            dld_delivery->network.satellite.modulation |= (ROLL_OFF_AUTO) << 3;
        }
        else
        {
            dld_delivery->network.satellite.modulation |=  (ptr_fdca[(*bytes)]) << 3;
        }
        (*bytes)++;

        dld_delivery->network.satellite.FEC_inner = ptr_fdca[(*bytes)++];
        dld_delivery->network.satellite.polarisation = ptr_fdca[(*bytes)++];
    }
    else
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BytesToDeliveryDesc", "ERROR: Not supported delivery tag 0x%x", dld_delivery->tag));
    }

}

/***************************************************************************
Function Name  : BytesToTFTPDesc
Description    : Converts series of byte to TFTP delivery structure as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *ptr_fdca - Pointer to a FDCA byte array.
    (OUT): *tftp - Pointer to a DLD_TFTP_DELIVERY structure to be filled.
    (OUT): *bytes_read - Number of bytes read.
Global Effects :
Returns        : None
****************************************************************************/
static void BytesToTFTPDesc(DLD_TFTP_DELIVERY *tftp, UBYTE *ptr_fdca, USHORT *bytes_read)
{
    UBYTE i = 0;
    
    /*  Read  delivery network field for TFTP download*/
    tftp->ip_address_type = ptr_fdca[(*bytes_read)++];
    
    if(tftp->ip_address_type == 0)
    {
        /* Skip 12 bytes for compatibilty with IPv6 */
        (*bytes_read) += IPV4_PADDING_BYTES;
    
        /* Copy the TFTP server's IPv4 address */
        for(i = 0; i < 4; i++)
        {
            tftp->tftp_server_address.ip_v4_address[i] = ptr_fdca[(*bytes_read)++];
        }
    }
    else
    {
        /* Copy the TFTP server's IPv6 address */
        for(i = 0; i < 16; i++)
        {
            tftp->tftp_server_address.ip_v6_address[i] = ptr_fdca[(*bytes_read)++];
        }
    }
    
    GetUshortFromTwoUbytes(ptr_fdca[(*bytes_read)], ptr_fdca[(*bytes_read) + 1], &tftp->port_no);
    (*bytes_read) += 2;
    
    tftp->time_out = ptr_fdca[(*bytes_read)++];
    tftp->retries = ptr_fdca[(*bytes_read)++];
    
    (void)memset(&(tftp->filename[0]), 0, DLD_TFTP_FILENAME_LEN);
    (void)memcpy(&(tftp->filename[0]), &ptr_fdca[(*bytes_read)], DLD_TFTP_FILENAME_LEN);
    (*bytes_read) += DLD_TFTP_FILENAME_LEN;

}

/***************************************************************************
Function Name  : BytesToFdca
Description    : Converts series of byte to DLD_FDCA structure as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *ptr_fdca - Pointer to a FDCA byte array.
    (OUT): *dld_fdca - Pointer to a DLD_FDCA structure to be filled.
    (OUT): *bytes_used - Number of bytes read.
Global Effects :
Returns        : None
****************************************************************************/
void BytesToFdca(UBYTE *ptr_fdca, DLD_FDCA *dld_fdca, USHORT *bytes_used)
{
    UBYTE pol_mode;
    UBYTE invert;
    USHORT bytes = 0;
    UBYTE i;
#ifdef HYBRID_FDCA_USED
    UBYTE delivery_tag_index;
    UBYTE unused_bytes_of_delivery_desc = TOTAL_SIZE_ALLOTED_IN_FDCA_FOR_TUNING_PARAMETERS; /* No of bytes dedicated for delivery descriptors in FDCA */
    UBYTE no_of_del_defined_in_hyb_comb = 0;
    UBYTE hyb_comb_in_use = f_hybrid_fdca_combination; /* combination of delivery desc supported */
    UBYTE del_desc_updated = 0;

    /* preset delivery to 0 in FDCA structure */
    (void)memset((void *) &dld_fdca->delivery[0], 0, (sizeof(DLD_DELIVERY_DESC) * MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA));

#endif /* HYBRID_FDCA_USED */

    *bytes_used = 0;

    dld_fdca->version_number = ptr_fdca[bytes++];
    dld_fdca->activation_byte_loader1 = ptr_fdca[bytes++];
    dld_fdca->activation_byte_loader2 = ptr_fdca[bytes++];
    dld_fdca->reserved1 = ptr_fdca[bytes++]; /* Reserved */

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &dld_fdca->region_id);
    bytes += 2;

    dld_fdca->sys_op_mode = ptr_fdca[bytes++];

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &dld_fdca->sw_upgrade_version_loader1);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           &dld_fdca->sw_upgrade_version_loader2);
    bytes += 2;

#ifdef HYBRID_FDCA_USED
    /* exract no of delivery desc supported by box from the variable
    f_hybrid_fdca_combination set specific to project*/
    while(hyb_comb_in_use != 0)
    {
        no_of_del_defined_in_hyb_comb += (hyb_comb_in_use & 0x01);

        hyb_comb_in_use = hyb_comb_in_use >> 1;
    }

     DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BytesToFdca", "bytes = %d", bytes));

    for(delivery_tag_index = 0; ((delivery_tag_index < MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA) &&
        (no_of_del_defined_in_hyb_comb > 0)); delivery_tag_index++)
    {
        dld_fdca->delivery[delivery_tag_index].tag = ptr_fdca[bytes++];

        /* reduce number of unused bytes by one for delivery tag */
        unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 1;

        if( (f_hybrid_fdca_combination & FDCA_DELIVERY_TERRESTRIAL_BIT_MASK) && /* Whether supported in HYBRID_FDCA_COMBINATION? */
            ((del_desc_updated & FDCA_DELIVERY_TERRESTRIAL_BIT_MASK) == 0) && /* Whether repeated? */
            (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_TERRESTRIAL) ) /* Whether terrestrial? */
        {

            BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery[delivery_tag_index], &bytes);

            /* Total 20 bytes are reserved for TERRESTRIAL, out of which 13 bytes are used and
               remaining 7 bytes are reserved for future use. */
            bytes += 7;

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 19;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_TERRESTRIAL_BIT_MASK;
            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

        }
        else if( (f_hybrid_fdca_combination & FDCA_DELIVERY_CABLE_BIT_MASK) &&
                 ((del_desc_updated & FDCA_DELIVERY_CABLE_BIT_MASK) == 0) &&
                 (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_CABLE) )
        {
             DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BytesToFdca", "FD_DELIVERY_TAG_CABLE"));

            BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery[delivery_tag_index], &bytes);

            /* Total 20 bytes are reserved for CABLE, out of which 12 bytes are used and
               remaining 8 bytes are reserved for future use. */
            bytes += 8;

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 19;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_CABLE_BIT_MASK;
            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

        }
        else if( (f_hybrid_fdca_combination & FDCA_DELIVERY_IP_MULTICAST_BIT_MASK) &&
                 ((del_desc_updated & FDCA_DELIVERY_IP_MULTICAST_BIT_MASK) == 0) &&
                 (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_IP_MULTICAST) )
        {

            BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery[delivery_tag_index], &bytes);

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 36;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_IP_MULTICAST_BIT_MASK;
            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

        }
        else if( (f_hybrid_fdca_combination & FDCA_DELIVERY_IPTV_BIT_MASK) &&
                 (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_IPTV) &&
                 (delivery_tag_index == 0) )
        {
            /* For HYBRID FDCA if IP_TV (ip multicast + tftp) is supported, any other delivery descriptors
               can not be present. And it should be the first descriptor. It is a limitation */

            BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery[delivery_tag_index], &bytes);

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 89;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_IPTV_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

            /* Break as we dont support any more desc*/
            break;
        }
        else if( (f_hybrid_fdca_combination & FDCA_DELIVERY_TFTP_BIT_MASK) &&
                 ((del_desc_updated & FDCA_DELIVERY_TFTP_BIT_MASK) == 0) &&
                 (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_TFTP) )

        {
            BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery[delivery_tag_index], &bytes);

            /* Update the bytes with 14 for reserved bytes */
            bytes += 14;
            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 67;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_TFTP_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

        }
        else if( (f_hybrid_fdca_combination & FDCA_DELIVERY_SATELLITE_BIT_MASK) &&
            ((del_desc_updated & FDCA_DELIVERY_SATELLITE_BIT_MASK) == 0) &&
            (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_SATELLITE))
        {

            /* Since lnb is not part of fdca delivery structure, we update lnb over here */
            GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo1);
            bytes += 2;

            GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo2);
            bytes += 2;

            invert = ptr_fdca[bytes++];
            dld_fdca->lnb.invert = (BOOLEAN)invert;

            pol_mode = ptr_fdca[bytes++];
            dld_fdca->lnb.polarisation_mode = (POLARISATION_MODES)pol_mode;

            BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery[delivery_tag_index], &bytes);

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 19;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

            /* Mark updated, one delivery type is supported only once, its a design limitation*/
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_SATELLITE_BIT_MASK;
        }
        else
        {
            FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BytesToFdca", "ERROR: Not supported HYBRID_FDCA_COMBINATION 0x%x", f_hybrid_fdca_combination));
        }
    }

    if(no_of_del_defined_in_hyb_comb <= 0)
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "BytesToFdca", "The check for all the delivery desc supported is done"));
    }

    /* Skip unused bytes in 104 bytes allocated for delivery descriptors */

    bytes += unused_bytes_of_delivery_desc;

#else /* !HYBRID_FDCA_USED */

    dld_fdca->delivery.tag = ptr_fdca[bytes++];

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE)
    {
        /* Since lnb is not part of fdca delivery structure, we update lnb over here */
        GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo1);
        bytes += 2;

        GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->lnb.lo2);
        bytes += 2;

        invert = ptr_fdca[bytes++];
        dld_fdca->lnb.invert = (BOOLEAN)invert;

        pol_mode = ptr_fdca[bytes++];
        dld_fdca->lnb.polarisation_mode = (POLARISATION_MODES)pol_mode;
    }

    BytesToDeliveryDesc(ptr_fdca, &dld_fdca->delivery, &bytes);

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    {
        bytes += 88; /* skip reseved ( 4(reserved) + 84(tuning extension reserved) */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_CABLE)
    {
        /* Skip 92 = 8 (reserved) + 84 (tuning extension reserved bytes) */
        bytes += 92;
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IPTV)
    {
        bytes += 14; /* skip reserved */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IMLM)
    {
        bytes += 4;  /* 15 bytes used for SAT_GENERIC-IMLM. Remaining 4 reserved bytes skipped */
        bytes += 84; /* 84 bytes of tuning extension skipped */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IP_MULTICAST)
    {
        /* 36 bytes are considered inside BytesToDeliveryDesc */
        /* 1 byte delivery tag */
    	bytes += 67;
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE) /* FD_DELIVERY_TAG_SATELLITE */
    {
        bytes += 84; /* 84 bytes of tuning extension skipped */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TFTP)
    {
        /* 53 bytes are considered inside BytesToDeliveryDesc */
        /* 1 byte delivery tag, 14 bytes are for reserved bytes and 36 bytes are for tuning extension */
        bytes += 50;
    }
    else
    {
        /* delivery tag doesn't match */
        /* total size allocated for tuning parameters */
        /* skip 103 bytes since delivery tag is already considered */
        bytes += 103;
    }
	
#endif /* HYBRID_FDCA_USED */

    dld_fdca->video_std = ptr_fdca[bytes++];
    dld_fdca->channel_mode = (CHANNEL_MODE)ptr_fdca[bytes++];
    dld_fdca->channel_number = ptr_fdca[bytes++];
    dld_fdca->av_port = ptr_fdca[bytes++];

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->horz_resolution);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->vert_resolution);
    bytes += 2;

    GetUshortFromTwoUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1], &dld_fdca->scan_rate);
    bytes += 2;

    dld_fdca->scan_mode = ptr_fdca[bytes++];
    dld_fdca->diseqc_mode = ptr_fdca[bytes++];

    /* Update DiSEqC bytes */
    for (i = 0; i < 32; ++i)
    {
        dld_fdca->diseqc_str[i] = ptr_fdca[bytes++];
    }

#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    /*Update application id in FDCA*/
    dld_fdca->application_id = ptr_fdca[bytes++];
#endif
    /*
    ** Reserve bytes
    ** This required has the value stored in this bytes are used by bootloader
    ** so it must not be lost during the read/write operation from middleware
    ** side. Ref CQ155141.
    */
    for (i = 0; i < FDCA_NDS_RESERVED; ++i)
    {
        dld_fdca->reserved2[i] = ptr_fdca[bytes++];
    }

    GetUlongFromFourUbytes(ptr_fdca[bytes], ptr_fdca[bytes+1],
                           ptr_fdca[bytes+2], ptr_fdca[bytes+3], &dld_fdca->crc);
    bytes += 4;

    *bytes_used = bytes;
}


/***************************************************************************
Function Name  : DeliveryDescToBytes
Description    : Converts DLD_DELIVERY_DESC structure to series of byte to
                 as per STA-7950.
Parameters     :
                (OUT: *ptr_fdca - Pointer to a FDCA byte array.
                (IN): *dld_delivery - Pointer to a DLD_DELIVERY_DESC structure to be filled.
                (OUT): *bytes - Number of bytes read.
Returns        : None
****************************************************************************/
static void DeliveryDescToBytes(DLD_DELIVERY_DESC *dld_delivery, UBYTE *ptr_fdca, USHORT *bytes)
{
    UBYTE roll_off_factor;

    if (dld_delivery->tag == FD_DELIVERY_TAG_TERRESTRIAL)
    { /* TERRESTRIAL */


        PutUlongIntoFourUbytes(dld_delivery->network.terrestrial.frequency,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.bandwidth;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.constellation;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.hierarchy_info;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.code_rate_hi;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.code_rate_lo;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.guard_interval;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.transmission_mode;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.other_frequency_flag;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.modulation_system;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.plp_id;
        ptr_fdca[(*bytes)++] = dld_delivery->network.terrestrial.signalling_format;

    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_CABLE)
    { /* CABLE */


        PutUlongIntoFourUbytes(dld_delivery->network.cable.frequency,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        PutUlongIntoFourUbytes(dld_delivery->network.cable.symbol_rate,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        ptr_fdca[(*bytes)++] = dld_delivery->network.cable.modulation;
        ptr_fdca[(*bytes)++] = dld_delivery->network.cable.FEC_inner;
        ptr_fdca[(*bytes)++] = dld_delivery->network.cable.FEC_outer;

    }
    else if(dld_delivery->tag == FD_DELIVERY_TAG_IP_MULTICAST)
    {/* IP_MULTICAST */

        ptr_fdca[(*bytes)++] = (UBYTE)dld_delivery->network.ip.multicast_delivery.ip_address_type;

        if(dld_delivery->network.ip.multicast_delivery.ip_address_type == 0)
        {
            /* Multicast Group IP address */

            /* Fill in with 0's for first 12 bytes to maintain
                compatibility with IPv6 */
            (void)memset(&ptr_fdca[(*bytes)], 0, IPV4_PADDING_BYTES);
            (*bytes) += IPV4_PADDING_BYTES;

            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
            (*bytes) += IPV4_ADDR_LENGTH;

            /* Multicast Source IP address */
            /* Fill in with 0's for first 12 bytes to maintain
            compatibility with IPv6 */
            (void)memset(&ptr_fdca[(*bytes)], 0, IPV4_PADDING_BYTES);
            (*bytes) += IPV4_PADDING_BYTES;

            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
            (*bytes) += IPV4_ADDR_LENGTH;
        }
        else
        {
            /* Multicast Group IP address */
            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
            (*bytes) += IPV6_ADDR_LENGTH;

            /* Multicast Source IP address */
            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
            (*bytes) += IPV6_ADDR_LENGTH;
        }

        PutUshortIntoTwoUbytes(dld_delivery->network.ip.multicast_delivery.port_no, &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes) + 1]);
        (*bytes) += 2;

        ptr_fdca[(*bytes)++] = dld_delivery->network.ip.multicast_delivery.download_time_out;

    }
#ifndef HYBRID_FDCA_USED
    else if ((dld_delivery->tag == FD_DELIVERY_TAG_SATELLITE) && (IsSatGenericTuningEnabled()))
    {
       /* Satellite Generic Tuning - IMLM */

        PutUlongIntoFourUbytes(dld_delivery->network.satellite.frequency,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        PutUlongIntoFourUbytes(dld_delivery->network.satellite.symbol_rate,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        if ((dld_delivery->network.satellite.modulation == BPSK_TYPE_1) ||
            (dld_delivery->network.satellite.modulation == BPSK_TYPE_2))
        {
            ptr_fdca[(*bytes)++] = FD_BPSK; /* Should be BPSK (Value 2) for Raysat */
        }
        else
        {
            (*bytes)++; /* By-pass this value */
        }
        ptr_fdca[(*bytes)++] = dld_delivery->network.satellite.FEC_inner;

        ptr_fdca[(*bytes)++] = dld_delivery->network.satellite.polarisation;

        PutUshortIntoTwoUbytes(dld_delivery->network.satellite.orbital_position, &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1]);
        (*bytes) += 2;

        ptr_fdca[(*bytes)++] = dld_delivery->network.satellite.west_east_flag;

        if (dld_delivery->network.satellite.modulation == BPSK_TYPE_1)
        {
            ptr_fdca[(*bytes)++] = FD_BPSK_NON_INVERTED;
        }
        else
        {
            ptr_fdca[(*bytes)++] = FD_BPSK_INVERTED;
        }

    }
#endif /* !HYBRID_FDCA_USED */
    else if(dld_delivery->tag == FD_DELIVERY_TAG_IPTV)
    {/* IPTV */
        ptr_fdca[(*bytes)++] = (UBYTE)dld_delivery->network.ip.multicast_delivery.ip_address_type;

        if(dld_delivery->network.ip.multicast_delivery.ip_address_type == 0)
        {
            /* Multicast Group IP address */

            /* Fill in with 0's for first 12 bytes to maintain
                compatibility with IPv6 */
            (void)memset(&ptr_fdca[(*bytes)], 0, IPV4_PADDING_BYTES);
            (*bytes) += IPV4_PADDING_BYTES;

            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
            (*bytes) += IPV4_ADDR_LENGTH;

            /* Multicast Source IP address */
            /* Fill in with 0's for first 12 bytes to maintain
            compatibility with IPv6 */
            (void)memset(&ptr_fdca[(*bytes)], 0, IPV4_PADDING_BYTES);
            (*bytes) += IPV4_PADDING_BYTES;

            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
            (*bytes) += IPV4_ADDR_LENGTH;
        }
        else
        {
            /* Multicast Group IP address */
            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.multicast_group_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
            (*bytes) += IPV6_ADDR_LENGTH;

            /* Multicast Source IP address */
            (void)memcpy(&ptr_fdca[(*bytes)], &(dld_delivery->network.ip.multicast_delivery.source_ip_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
            (*bytes) += IPV6_ADDR_LENGTH;
        }

        PutUshortIntoTwoUbytes(dld_delivery->network.ip.multicast_delivery.port_no, &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes) + 1]);
        (*bytes) += 2;

        ptr_fdca[(*bytes)++] = dld_delivery->network.ip.multicast_delivery.download_time_out;

        /* Fill the TFTP delivry desc values into byte array */
        TFTPDescToBytes(&(dld_delivery->network.ip.tftp_delivery), ptr_fdca, bytes);
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_TFTP)
    {
        TFTPDescToBytes(&(dld_delivery->network.tftp), ptr_fdca, bytes);
    }
    else if (dld_delivery->tag == FD_DELIVERY_TAG_SATELLITE) /* Satellite DVB-S or DVB-S2 */
    {/* SATTELITE */

        PutUlongIntoFourUbytes(dld_delivery->network.satellite.frequency,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        PutUlongIntoFourUbytes(dld_delivery->network.satellite.symbol_rate,
                               &ptr_fdca[(*bytes)], &ptr_fdca[(*bytes)+1],
                               &ptr_fdca[(*bytes)+2], &ptr_fdca[(*bytes)+3]);
        (*bytes) += 4;

        /* |     0    1     |        2         |  3    4  |  5  6  7 | */
        /* | modulation_type| modulation_system| roll_off | others   | */
        /* Modulation system is DVB-S */
        ptr_fdca[(*bytes)++] = GET_MODULATION_SYSTEM(dld_delivery->network.satellite.modulation);

        /*  Modulation system*/
        if(GET_MODULATION_SYSTEM(dld_delivery->network.satellite.modulation) == DVB_SYSTEM_DVB_S2)
        {
            /* Get Modualtion Type*/
            switch(GET_MODULATION_TYPE(dld_delivery->network.satellite.modulation))
            {
                case DVB_MODULATION_QPSK:
                    ptr_fdca[(*bytes)] = FD_QPSK;
                    break;

                    /* Modulation BPSK for DVB-S and 8PSK for DVB-S2 */
                case DVB_MODULATION_BPSK:
                    ptr_fdca[(*bytes)] = FD_SAT_8PSK;
                    break;
            }
            (*bytes)++;
        }
        else
        {
            ptr_fdca[(*bytes)++] = GET_MODULATION_TYPE(dld_delivery->network.satellite.modulation);
        }

        /* Get Roll-off factor */
        roll_off_factor = (UBYTE)GET_ROLL_OFF_FACTOR(dld_delivery->network.satellite.modulation);

        if(roll_off_factor == ROLL_OFF_AUTO)
        {
            ptr_fdca[(*bytes)++] = DEFAULT_FDCA_BYTE;
        }
        else
        {
            ptr_fdca[(*bytes)++] = roll_off_factor;
        }

        ptr_fdca[(*bytes)++] = dld_delivery->network.satellite.FEC_inner;
        ptr_fdca[(*bytes)++] = dld_delivery->network.satellite.polarisation;
    }
    else
    {
        FDCA_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE, "DeliveryDescToBytes", "ERROR: Not supported delivery tag 0x%x", dld_delivery->tag));
    }
	
}

/***************************************************************************
Function Name  : TFTPDescToBytes
Description    : Converts TFTP delivery structure into series of byte as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN)  : *tftp - Pointer to a DLD_TFTP_DELIVERY structure.
    (OUT) : *ptr_fdca - Pointer to a FDCA byte array to be filled.
    (OUT) : *bytes_read - Number of bytes read.
Global Effects :
Returns        : None
****************************************************************************/
static void TFTPDescToBytes(DLD_TFTP_DELIVERY *tftp, UBYTE *ptr_fdca, USHORT *bytes_read)
{

    /* Write delivery network field for tftp download*/
    ptr_fdca[(*bytes_read)++] = (UBYTE)tftp->ip_address_type;
    
    /* If IPv4 address */
    if(tftp->ip_address_type == 0)
    {
        /* Fill in with 0's for first 12 bytes to maintain
        compatibility with IPv6 */
        (void)memset(&ptr_fdca[(*bytes_read)], 0, IPV4_PADDING_BYTES);
        (*bytes_read) += IPV4_PADDING_BYTES;
    
        (void)memcpy(&ptr_fdca[(*bytes_read)], &(tftp->tftp_server_address.ip_v4_address[0]), IPV4_ADDR_LENGTH);
        (*bytes_read) += IPV4_ADDR_LENGTH;
    }
    else
    {
        /* Copy the TFTP server's IPv6 address */
        (void)memcpy(&ptr_fdca[(*bytes_read)], &(tftp->tftp_server_address.ip_v6_address[0]), IPV6_ADDR_LENGTH);
        (*bytes_read) += IPV6_ADDR_LENGTH;
    }
    
    PutUshortIntoTwoUbytes(tftp->port_no, &ptr_fdca[(*bytes_read)], &ptr_fdca[(*bytes_read)+1]);
    (*bytes_read) += 2;
    
    ptr_fdca[(*bytes_read)++] = tftp->time_out;
    ptr_fdca[(*bytes_read)++] = tftp->retries;
    
    (void)memcpy(&ptr_fdca[(*bytes_read)], &(tftp->filename[0]), DLD_TFTP_FILENAME_LEN);
    (*bytes_read) += DLD_TFTP_FILENAME_LEN;

}

/***************************************************************************
Function Name  : FdcaToBytes
Description    : Converts DLD_FDCA structure into a series of bytes as per STA-7950.
Pre            : None of the pointer paramters should be NULL.
Post           :
Parameters     :
    (IN) : *dld_fdca - Pointer to DLD_FDCA structure.
    (OUT): *ptr_fdca - Pointer to byte array, which will filled as per FDCA structure.
    (OUT): *bytes_used - Number of bytes written in byte array.
Global Effects :
Returns        : None.
****************************************************************************/
void FdcaToBytes(DLD_FDCA *dld_fdca, UBYTE *ptr_fdca, USHORT *bytes_used)
{
    USHORT bytes = 0;
    uint32_t crc;
    UBYTE i;
#ifdef HYBRID_FDCA_USED
    UBYTE delivery_tag_index;
    UBYTE unused_bytes_of_delivery_desc = TOTAL_SIZE_ALLOTED_IN_FDCA_FOR_TUNING_PARAMETERS; /* No of bytes reserved for delivery descriptors in FDCA */
    UBYTE no_of_del_defined_in_hyb_comb = 0;
    UBYTE hyb_comb_in_use = f_hybrid_fdca_combination; /* no of delivery desc supported */
    UBYTE del_desc_updated = 0;
#endif /* HYBRID_FDCA_USED */

    *bytes_used = 0;

    ptr_fdca[bytes++] = dld_fdca->version_number;
    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader1;
    ptr_fdca[bytes++] = dld_fdca->activation_byte_loader2;
    ptr_fdca[bytes++] = dld_fdca->reserved1; /* Reserved */

    PutUshortIntoTwoUbytes(dld_fdca->region_id, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->sys_op_mode;

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->sw_upgrade_version_loader2, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

#ifdef HYBRID_FDCA_USED
    /* exract no of delivery desc supprted by box from the macro
    f_hybrid_fdca_combination set specific to project*/
    while(hyb_comb_in_use != 0)
    {
        no_of_del_defined_in_hyb_comb += (hyb_comb_in_use & 0x01);

        hyb_comb_in_use = hyb_comb_in_use >> 1;
    }

    DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FdcaToBytes", "bytes = %d", bytes));

    for(delivery_tag_index = 0; ((delivery_tag_index < MAX_DELIVERY_TAG_SUPPORTED_IN_HYDBRID_FDCA) &&
        (no_of_del_defined_in_hyb_comb > 0)); delivery_tag_index++)
    {
        ptr_fdca[bytes++] = dld_fdca->delivery[delivery_tag_index].tag;

        /* reduce number of unused bytes by one for delivery tag */
        unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 1;

        if((f_hybrid_fdca_combination & FDCA_DELIVERY_TERRESTRIAL_BIT_MASK) && /* Whether supported in HYBRID_FDCA_COMBINATION? */
           ((del_desc_updated & FDCA_DELIVERY_TERRESTRIAL_BIT_MASK) == 0) && /* Whether repeated? */
           (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_TERRESTRIAL)) /* Whether terrestrial? */
        {

            DeliveryDescToBytes(&dld_fdca->delivery[delivery_tag_index], ptr_fdca, &bytes);

            /* Total 20 bytes are reserved for TERRESTRIAL, out of which 13 bytes are used and
               remaining 7 bytes are reserved for future use. */
            bytes += 7;

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 19;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_TERRESTRIAL_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;
        }
        else if((f_hybrid_fdca_combination & FDCA_DELIVERY_CABLE_BIT_MASK) &&
                ((del_desc_updated & FDCA_DELIVERY_CABLE_BIT_MASK) == 0) &&
                (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_CABLE))
        {

            DeliveryDescToBytes(&dld_fdca->delivery[delivery_tag_index], ptr_fdca, &bytes);

            /* Total 20 bytes are reserved for CABLE, out of which 12 bytes are used and
               remaining 8 bytes are reserved for future use. */
            bytes += 8;

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 19;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_CABLE_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;
        }
        else if((f_hybrid_fdca_combination & FDCA_DELIVERY_IP_MULTICAST_BIT_MASK) &&
                ((del_desc_updated & FDCA_DELIVERY_IP_MULTICAST_BIT_MASK) == 0) &&
                (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_IP_MULTICAST))
        {

            DeliveryDescToBytes(&dld_fdca->delivery[delivery_tag_index], ptr_fdca, &bytes);

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 36;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_IP_MULTICAST_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;
        }
        else if((f_hybrid_fdca_combination & FDCA_DELIVERY_IPTV_BIT_MASK) &&
                (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_IPTV) &&
                (delivery_tag_index == 0))
        {

            DeliveryDescToBytes(&dld_fdca->delivery[delivery_tag_index], ptr_fdca, &bytes);

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 89;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_IPTV_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

            /* Break as we dont support any more desc*/
            break;
        }
        else if((f_hybrid_fdca_combination & FDCA_DELIVERY_TFTP_BIT_MASK) &&
                ((del_desc_updated & FDCA_DELIVERY_TFTP_BIT_MASK) == 0) &&
                (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_TFTP))
        {
            DeliveryDescToBytes(&dld_fdca->delivery[delivery_tag_index], ptr_fdca, &bytes);

            /* Update the bytes with 14 for reserved bytes */
            bytes += 14;
            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 67;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_TFTP_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

        }
        else if((f_hybrid_fdca_combination & FDCA_DELIVERY_SATELLITE_BIT_MASK) &&
                ((del_desc_updated & FDCA_DELIVERY_SATELLITE_BIT_MASK) == 0) &&
                (dld_fdca->delivery[delivery_tag_index].tag == FD_DELIVERY_TAG_SATELLITE))
        {

            /* Since lnb is not part of fdca delivery structure, we update lnb over here */
            PutUshortIntoTwoUbytes(dld_fdca->lnb.lo1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
            bytes += 2;

            PutUshortIntoTwoUbytes(dld_fdca->lnb.lo2, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
            bytes += 2;

            ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.invert;
            ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.polarisation_mode;

            DeliveryDescToBytes(&dld_fdca->delivery[delivery_tag_index], ptr_fdca, &bytes);

            /* Update the no of unused bytes */
            unused_bytes_of_delivery_desc = unused_bytes_of_delivery_desc - 19;

            /* Mark updated, one delivery type is supported only once, its a design limitation */
            del_desc_updated = del_desc_updated | FDCA_DELIVERY_SATELLITE_BIT_MASK;

            /* Decrement no of updated delivery tags */
            no_of_del_defined_in_hyb_comb--;

        }
        else
        {
            FDCA_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "FdcaToBytes",  "ERROR: Not supported HYBRID_FDCA_COMBINATION 0x%x Tag %u",
                f_hybrid_fdca_combination, dld_fdca->delivery[delivery_tag_index].tag));
        }
    }

    if(no_of_del_defined_in_hyb_comb <= 0)
    {
        FDCA_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE, "FdcaToBytes",  "The check for all the delivery desc supported is done"));
    }

    /* Skip unused bytes in 104 bytes allocated for delivery descriptors */
    bytes += unused_bytes_of_delivery_desc;

#else /* !HYBRID_FDCA_USED */

    if ((IsSatGenericTuningEnabled()) && (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE))
    {
        ptr_fdca[bytes++] = FD_DELIVERY_TAG_IMLM;
    }
    else
    {
        ptr_fdca[bytes++] = dld_fdca->delivery.tag;
    }

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE)
    {
        /* Since lnb is not part of fdca delivery structure, we update lnb over here */
        PutUshortIntoTwoUbytes(dld_fdca->lnb.lo1, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
        bytes += 2;

        PutUshortIntoTwoUbytes(dld_fdca->lnb.lo2, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
        bytes += 2;

        ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.invert;
        ptr_fdca[bytes++] = (UBYTE)dld_fdca->lnb.polarisation_mode;
    }

    DeliveryDescToBytes(&dld_fdca->delivery, ptr_fdca, &bytes);

    if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TERRESTRIAL)
    {
        bytes += 88; /* skip reseved ( 4(reserved) + 84(tuning extension reserved) */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_CABLE)
    {
        /* Skip 92 = 8 (reserved) + 84 (tuning extension reserved bytes) */
        bytes += 92;
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IPTV)
    {
        bytes += 14; /* skip reserved */
    }
    else if ( (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE) && (IsSatGenericTuningEnabled()))
    {
        bytes += 4;  /* 15 bytes used for SAT_GENERIC-IMLM. Remaining 4 reserved bytes skipped */
        bytes += 84; /* 84 bytes of tuning extension skipped */
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_IP_MULTICAST)
    {
        /* 36 bytes are considered inside BytesToDeliveryDesc */
        /* 1 byte delivery tag */
        bytes += 67;
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_TFTP)
    {
        /* 53 bytes are considered inside BytesToDeliveryDesc */
        /* 1 byte delivery tag, 14 bytes are for reserved bytes and 36 bytes are for tuning extension */
        bytes += 50;
    }
    else if (dld_fdca->delivery.tag == FD_DELIVERY_TAG_SATELLITE) /* FD_DELIVERY_TAG_SATELLITE */
    {
        bytes += 84; /* 84 bytes of tuning extension skipped */
    }
    else
    {
        /* delivery tag doesn't match */
        /* total size allocated for tuning parameters */
        /* skip 103 bytes since delivery tag is already considered */
        bytes += 103;
    }
	
#endif /* HYBRID_FDCA_USED */

    ptr_fdca[bytes++] = dld_fdca->video_std;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->channel_mode;
    ptr_fdca[bytes++] = dld_fdca->channel_number;
    ptr_fdca[bytes++] = dld_fdca->av_port;

    PutUshortIntoTwoUbytes(dld_fdca->horz_resolution, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->vert_resolution, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    PutUshortIntoTwoUbytes(dld_fdca->scan_rate, &ptr_fdca[bytes], &ptr_fdca[bytes+1]);
    bytes += 2;

    ptr_fdca[bytes++] = (UBYTE)dld_fdca->scan_mode;
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->diseqc_mode;

    /* Update DiSEqC bytes */
    for (i = 0; i < 32; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->diseqc_str[i];
    }

#ifdef GET_VENDOR_LOADER_APP_ID_TRIGGER
    /*Update the application id*/
    ptr_fdca[bytes++] = (UBYTE)dld_fdca->application_id;
#endif
    /*
    ** Reserve bytes
    ** This required has the value stored in this bytes are used by bootloader
    ** so it must not be lost during the read/write operation from middleware
    ** side. Ref CQ155141.
    */
    for (i = 0; i < FDCA_NDS_RESERVED; ++i)
    {
        ptr_fdca[bytes++] = dld_fdca->reserved2[i];
    }

    CalculateCrc((UBYTE*)&ptr_fdca[0], (uint32_t)NVM_FDCA_LENGTH-4, &crc);

    PutUlongIntoFourUbytes(crc, &ptr_fdca[bytes], &ptr_fdca[bytes+1],
                           &ptr_fdca[bytes+2], &ptr_fdca[bytes+3]);
    bytes += 4;

    *bytes_used = bytes;
}
#endif /* FDCA_256 */

/***************************************************************************
Function Name  : WriteFdca
Description    : Saves FDCA to NV memory
Pre            : Paramter must not be NULL pointer.
Post           :
Parameters     :
    (IN) : *fdca - Pointer to FDCA structure which needs to be saved to NV memory.
Global Effects :
Returns        :
    OK - For no errors.
    Error Code - As returned from HDI or Core call.
****************************************************************************/
STATUS WriteFdca(DLD_FDCA *fdca)
{
    STATUS status = ERROR;
    USHORT bytes = 0;
    UBYTE fdca_block[NVM_FDCA_LENGTH] = {0};
    UBYTE attempts = 0;
    DLD_FDCA curr_fdca = {0};

    /* Read the Current FDCA */
    (void)ReadFdca(&curr_fdca);

#ifndef HYBRID_FDCA_USED
    (void)WriteFdca_SuperLNB(fdca);
#endif

    /* Check if FDCA is modified */
    if ( memcmp((void *)&curr_fdca, (void *)fdca, sizeof(DLD_FDCA)) != 0 )
    {

	/*
	 * This is added to set the defualt value to 0xFF as the Loader always keeps FDCA defualt unused values oxFF, 
	 * we should not over write this with 0x00.
	 * DEFAULT_FDCA_BYTE is defined as 0xFF.
	 */
        memset(&fdca_block, DEFAULT_FDCA_BYTE, NVM_FDCA_LENGTH);			
	
        /* Convert the FDCA structure to byte array before storing */
        FdcaToBytes(fdca, &fdca_block[0], &bytes);

        do
        {
            attempts++;
            status = NVM_WriteDataToCoreArea(NVM_FDCA_BASE, NVM_FDCA_LENGTH, &fdca_block[0]);
        } while ((status != OK) && (attempts < MAX_FDCA_READ_WRITE_ATTEMPTS));

        if (status == OK)
        {
            /* Update the current FDCA value. */
            (void)memcpy((void *)&f_current_fdca, (void *)fdca, sizeof(DLD_FDCA));
        }
    }
    else
    {
        /* Return status OK has there is no change in FDCA structure */
        status= OK;
    }

    return (status);
}

/***************************************************************************
Function Name  : ReadFdca
Description    : Reads the FDCA data from NV memory.
Pre            : Paramter must not be NULL pointer.
Post           :
Parameters     :
    (OUT): *fdca - Pointer to the FDCA strcuture which needs to be filled.
Global Effects :
Returns        :
    OK - On reading the FDCA successfully.
    ERROR - On Read error or CRC failure.
****************************************************************************/
STATUS ReadFdca(DLD_FDCA *fdca)
{
    STATUS status = OK;
    USHORT bytes = 0;
    UBYTE attempts = 0;
    UBYTE fdca_block[NVM_FDCA_LENGTH] = {0};

    /* Extract FDCA values from NVRAM if its not done,
       (Executed ONLY once after Main image gets loaded)
     */
    if(f_read_fdca == TRUE)
    {
        do
        {
            attempts++;
            status = NVM_ReadDataFromCoreArea(NVM_FDCA_BASE, NVM_FDCA_LENGTH, &fdca_block[0]);
            if (OK == status)
            {
                /* Reset global structure to make sure that always copy valid data */
                memset(&f_current_fdca, 0, sizeof (DLD_FDCA));

                /* Convert the byte array into FDCA structure data */
                BytesToFdca(&fdca_block[0], &f_current_fdca, &bytes);

                /* Check for the CRC of the FDCA block */
                if(ValidateCrc(&fdca_block[0], (uint32_t)NVM_FDCA_LENGTH-4, f_current_fdca.crc) == FALSE)
                {
                    status = ERROR;
                }
                else
                {
                    f_read_fdca = FALSE;
                }
            }
        } while((status != OK) && (attempts < MAX_FDCA_READ_WRITE_ATTEMPTS));
    }

    /* always return data from cache */
    (void)memcpy((void *)fdca, (void *)&f_current_fdca, sizeof(DLD_FDCA));

    return (status);
}

/***************************************************************************
Function Name   : IsFlashHeaderFdcaValid
Description     : validate whether flash header fdca is valid.
Parameters      : ptr_fdca, fh_fdca_crc
Returns         : BOOLEAN
***************************************************************************/
BOOLEAN IsFlashHeaderFdcaValid(_in_ UBYTE *ptr_fdca, _in_ uint32_t fh_fdca_crc)
{
    BOOLEAN is_fdca_valid = FALSE;

    /* Check whether calculated CRC is equal to FDCA crc */
    if( ValidateCrc(ptr_fdca, (uint32_t)NVM_FDCA_LENGTH - 4, fh_fdca_crc) == TRUE )
    {
      is_fdca_valid = TRUE;  
    }

    return (is_fdca_valid);
}

#ifdef UPDATE_FDCA_TO_CORE_NVRAM
/***************************************************************************
*   Function Name  : WriteFdcaDataToCoreNvramArea
*
*   Description       : This function reads the FDCA & writes the parameters like 525 video std,
*                             625 video std, Channel mode & RF Channel number which are required
*                             for GTV project to NVRAM area.
*
*   Parameters       : uint32_t mask (IN): The mask that mentions that which all members of
*                              FDCA structure has to be stored in core NVRAM area
*
*   Returns            :  OK - On reading the FDCA successfully.
*                             NOT_OK - On Read error or CRC failure.
****************************************************************************/
STATUS WriteFdcaDataToCoreNvramArea (uint32_t mask)
{
    DLD_FDCA fdca;
    STATUS status = NOT_OK;

    /* Read the FDCA data & write the required data to NVRAM Area */
    if ( ReadFdca(&fdca) == OK)
    {
        /* WARNING: this nvram write takes place on nvram init itself
        * and so, we SHOULD use HDI directly, instead CORE_WriteCoreNvram().
        * Else, it will crash due to sem. access.
        */
        if (mask & FDCA_525_VIDEO_STD_MASK)
        {
            status = NVM_WriteNvramWrapper(NVM_525_COMP_VIDEO, NVM_LEN_525_COMP_VIDEO,
                                                (UBYTE*)&fdca.video_std_525);
        }
        if (mask & FDCA_625_VIDEO_STD_MASK)
        {
            status |= NVM_WriteNvramWrapper(NVM_625_COMP_VIDEO, NVM_LEN_625_COMP_VIDEO,
                                      (UBYTE*)&fdca.video_std_625);
        }
        if (mask & FDCA_CHANNEL_NUMBER_MASK)
        {
            status |= NVM_WriteNvramWrapper(NVM_UHF_CH, NVM_LEN_UHF_CH,
                                      &fdca.channel_number);
        }
        if (mask & FDCA_CHANNEL_MODE_MASK)
        {
            status |= NVM_WriteNvramWrapper(NVM_DLD_STARTUP_OP_MODE, NVM_LEN_VHF_UHF_TYPE,
                                      (UBYTE*)&fdca.channel_mode);
        }
        if (mask & FDCA_LNB_MASK)
        {
            status |= NVM_WriteNvramWrapper(NVM_LNB_LO, NVM_LEN_LNB_LO,
                                      (UBYTE*)&fdca.lnb.lo1);
            status |= NVM_WriteNvramWrapper(NVM_LNB_LO2, NVM_LEN_LNB_LO2,
                                      (UBYTE*)&fdca.lnb.lo2);
	     /*
	       * The case of NVM_WriteNvramWrapper with NVM_LNB_SWITCH_POINT is removed as the
	       * FDCA structure is changed and sw_point member is removed from the FDCA structure.
	       * Refer CQ ULive02383216 for more details.
	       */
            status |= NVM_WriteNvramWrapper(NVM_LNB_POL_MODE, NVM_LEN_LNB_POL_MODE,
                                      (UBYTE*)&fdca.lnb.polarisation_mode);
            status |= NVM_WriteNvramWrapper(NVM_LNB_SPECTRUM_INVERT, NVM_LEN_LNB_SPECTRUM_INVERT,
                                      (UBYTE*)&fdca.lnb.invert);
        }
        if (mask & FDCA_OPERATING_MODE_MASK)
        {
            status |= NVM_WriteNvramWrapper(NVM_VHF_UHF_TYPE,NVM_LEN_DLD_STARTUP_OP_MODE,
                                      (UBYTE*)&fdca.sys_op_mode);
        }
    }

    return status;
}
#endif /* UPDATE_FDCA_TO_CORE_NVRAM */
                
