/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h> /* htons, ntohs, htonl, ntohl */


#include "system_common.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "pdm_fs.h"

#include "msm_mfs.h"
#include "msm_mfs_internal.h"
#include "mfs_low_internal.h"
#include "mfs_disk_man.h"
#include "mfs_algebra.h"
#include "mfs_util.h"
#include "mfs_gc.h"
#include "mfs_serialize.h"
#include "xtvfsapi.h"
#include "msm_util.h"
#include "msm_control.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_SERIALIZE_FILE_ID, "MFS_SERIALIZE");


/*************************************    SHARED PLANNER code  ************************/


/*
    -- Object Header --
    uint32_t total_size;
    uint16_t type;
    uint16_t ver;

    -- vfile Header --
    uint16_t shrec_info_block_size

    -- vfile Info --
    XI64 vfileMdiStartTime;
    XI64 vfileMdiEndTime;
    XI64 vfileMdiStartBytes;
    XI64 vfileMdiEndBytes;
    MFS_STORAGE_ENTITY_STATUS vfileStatus;

    -- shrec Header --
    uint16_t shrec_info_block_size

    -- shrec Info --
    XI64 shrecMdiEndTime;
    XI64 shrecMdiEndBytes;
    MFS_STORAGE_ENTITY_STATUS shrecStatus;
    MFS_SHREC_TYPE shrecType;

    -- Segment Header --
    uint16_t segments_info_block_size
    uint16_t num_of_segments

    -- N Segment Info --
    XI64 segStartTime;
    XI64 segStartBytes;
    XI64 segEndTime;
    XI64 segEndBytes;



total size              - 4 bytes
object type             - 2 bytes
object version          - 2 bytes

shrec_info_block_size   - 2 bytes (x)
shrec_info              - (x - 2) bytes

vfile_info_block_size   - 2 bytes (y)
vfile_info              - (y - 2) bytes

segment_info_block_size - 2 bytes (z)
num_of_segments         - 2 bytes
segment_info            - (z - 4) bytes

*/


#define MFS_NFF_OBJECT_TYPE 1U
#define MFS_NFF_OBJECT_VER  0U

/* total size and object type and version */
#define MFS_SIZE_OF_NFF_OBJ_HEADER (sizeof(uint32_t) + (2U * sizeof(uint16_t)))

#define MFS_SIZE_OF_SERIALIZED_64BIT_VAL (2U * sizeof(uint32_t))

#define MFS_SIZE_OF_BLOCK_SIZE (sizeof(uint16_t))

/* size of basic vFile info 4 64bit start/ends and vfile status */
#define MFS_SIZE_OF_VFILE_INFO ((4U * MFS_SIZE_OF_SERIALIZED_64BIT_VAL) + sizeof(uint32_t))

/* size of basic shrec info 2 64bit ends, shrec status, shrec type */
#define MFS_SIZE_OF_SHREC_INFO ((2U * MFS_SIZE_OF_SERIALIZED_64BIT_VAL) + sizeof(uint32_t) + sizeof(uint32_t))


/* num segments */
#define MFS_SIZE_OF_SEGMENT_INFO_HEADER (sizeof(uint16_t))

/* size of basic segment info 4 64bit start/ends */
#define MFS_SIZE_OF_SEGMENT_INFO ((4U * MFS_SIZE_OF_SERIALIZED_64BIT_VAL))


/** @brief Write 32bit unsigned integer in network byte order */
static void MFS_SERIALIZE_WriteUint32(uint8_t *ptr, uint32_t value, uint32_t *p_pos);

/** @brief Read 32bit unsigned integer from network byte order */
static void MFS_SERIALIZE_ReadUint32(const uint8_t *ptr, uint32_t *p_value, uint32_t *p_pos);

/** @brief Write 16bit unsigned integer to network byte order */
static void MFS_SERIALIZE_WriteUint16(uint8_t *ptr, uint16_t value, uint32_t *p_pos);

/** @brief Read 16bit unsigned integer from network byte order */
static void MFS_SERIALIZE_ReadUint16(const uint8_t *ptr, uint16_t *p_value, uint32_t *p_pos);

/** @brief Write 64bit signed integer in network byte order */
static void MFS_SERIALIZE_WriteXI64(uint8_t *ptr, const XI64 *val64, uint32_t *p_pos);

/** @brief Read 64bit signed integer from network byte order */
static void MFS_SERIALIZE_ReadXI64(const uint8_t *ptr, XI64 *val64, uint32_t *p_pos);


SYSTEM_STATUS SerializeVfileData(uint8_t *buf, uint32_t size, const MFS_STORAGE_VFILE_DATA *vfileData, uint32_t *p_pos);
SYSTEM_STATUS SerializeShrecData(uint8_t *buf, uint32_t size, const MFS_STORAGE_SHREC_DATA *shrecData, uint32_t *p_pos);
SYSTEM_STATUS SerializeSegmentData(uint8_t *buf, uint32_t size, const MFS_STORAGE_SHREC_SEGMENT_DATA *segmentData, int segNum, uint32_t *p_pos);

SYSTEM_STATUS DeSerializeVfileData(const uint8_t *buf, uint32_t size, MFS_STORAGE_VFILE_DATA *vfileData, uint32_t *p_pos);
SYSTEM_STATUS DeSerializeShrecData(const uint8_t *buf, uint32_t size, MFS_STORAGE_SHREC_DATA *shrecData, uint32_t *p_pos);
SYSTEM_STATUS DeSerializeSegmentData(const uint8_t *buf, uint32_t size, MFS_STORAGE_SHREC_SEGMENT_DATA **segmentData,  int *segNum, uint32_t *pos);


/** @brief Write 32bit unsigned integer in network byte order */
static void MFS_SERIALIZE_WriteUint32(uint8_t *ptr, uint32_t value, uint32_t *p_pos)
{
    uint32_t temp = htonl(value);
    memcpy(ptr+*p_pos, &temp, sizeof(uint32_t));
    *p_pos += sizeof(uint32_t);
}

/** @brief Read 32bit unsigned integer from network byte order */
static void MFS_SERIALIZE_ReadUint32(const uint8_t *ptr, uint32_t *p_value, uint32_t *p_pos)
{
    uint32_t temp;
    memcpy(&temp, ptr+*p_pos, sizeof(uint32_t));
    *p_value = ntohl(temp);
    *p_pos += sizeof(uint32_t);
}

/** @brief Write 16bit unsigned integer to network byte order */
static void MFS_SERIALIZE_WriteUint16(uint8_t *ptr, uint16_t value, uint32_t *p_pos)
{
    uint16_t temp = htons(value);
    memcpy(ptr+*p_pos, &temp, sizeof(uint16_t));
    *p_pos += sizeof(uint16_t);
}

/** @brief Read 16bit unsigned integer from network byte order */
static void MFS_SERIALIZE_ReadUint16(const uint8_t *ptr, uint16_t *p_value, uint32_t *p_pos)
{
    uint16_t temp;
    memcpy(&temp, ptr+*p_pos, sizeof(uint16_t));
    *p_value = ntohs(temp);
    *p_pos += sizeof(uint16_t);
}



/** @brief Write 64bit signed integer in network byte order */
static void MFS_SERIALIZE_WriteXI64(uint8_t *ptr, const XI64 *val64, uint32_t *p_pos)
{
    XLONG v_hi;
    XULONG v_low;

    XI64GetLong(val64, &v_hi, &v_low);
    v_hi = (XLONG)htonl((uint32_t)v_hi);
    v_low = htonl((uint32_t)v_low);

    memcpy(ptr+*p_pos, &v_hi, sizeof(uint32_t));
    *p_pos += sizeof(uint32_t);

    memcpy(ptr+*p_pos, &v_low, sizeof(uint32_t));
    *p_pos += sizeof(uint32_t);
}

/** @brief Read 64bit signed integer from network byte order */
static void MFS_SERIALIZE_ReadXI64(const uint8_t *ptr, XI64 *val64, uint32_t *p_pos)
{
    XLONG v_hi;
    XULONG v_low;

    memcpy(&v_hi, ptr+*p_pos , sizeof(uint32_t));
    *p_pos += sizeof(uint32_t);

    memcpy(&v_low, ptr+*p_pos, sizeof(uint32_t));
    *p_pos += sizeof(uint32_t);

    v_hi = (XLONG)ntohl((uint32_t)v_hi);
    v_low = ntohl((uint32_t)v_low);
    XI64SetLong(val64, v_hi, v_low);
}




SYSTEM_STATUS MFS_SERIALIZE_SerializeData(const MFS_STORAGE_VFILE_DATA *vfileData,
                                          const MFS_STORAGE_SHREC_DATA *shrecData,
                                          const MFS_STORAGE_SHREC_SEGMENT_DATA *segmentData,
                                          int segmentNum,
                                          uint8_t **buffer,
                                          uint32_t *length)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    uint32_t pos = 0U;
    uint32_t start_pos = 0U;
    uint8_t *buf = NULL;
    uint32_t totalSize;

    XDEBUG_DEFINE_FUNC_INFO("MFS_SERIALIZE_SerializeData");


    totalSize = MFS_SIZE_OF_NFF_OBJ_HEADER
     + MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_SHREC_INFO
     + MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_VFILE_INFO
     + MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_SEGMENT_INFO_HEADER + ((uint32_t)segmentNum * MFS_SIZE_OF_SEGMENT_INFO);

    status = MFSMemAlloc((XULONG)totalSize, (void**)&buf);
    XDEBUG_IF_ERROR_1(status, "MFSMemAlloc failed to allocate buffer of size %d", totalSize);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        MFS_SERIALIZE_WriteUint32(buf, 0U, &pos); /* Set TOTAL_SIZE to zero - update at end */
        MFS_SERIALIZE_WriteUint16(buf, MFS_NFF_OBJECT_TYPE, &pos);
        MFS_SERIALIZE_WriteUint16(buf, MFS_NFF_OBJECT_VER, &pos);

        status = SerializeVfileData(buf, totalSize, vfileData, &pos);
    }


    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SerializeShrecData(buf, totalSize, shrecData, &pos);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SerializeSegmentData(buf, totalSize, segmentData, segmentNum, &pos);
    }


    if (SYSTEM_STATUS_IS_OK(status))
    {
        MFS_SERIALIZE_WriteUint32(buf, pos, &start_pos); /* Set TOTAL_SIZE */

        /* return the buffer pointer and length */
        *buffer = buf;
        *length = pos;
    }

    return status;
}

SYSTEM_STATUS MFS_SERIALIZE_DeSerializeData(const uint8_t *buf, uint32_t length, MFS_STORAGE_VFILE_DATA *vfileData, MFS_STORAGE_SHREC_DATA *shrecData, MFS_STORAGE_SHREC_SEGMENT_DATA **segmentData, int *segmentNum)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    uint32_t pos = 0U;
    uint32_t totalBlockSize = 0U;
    uint16_t obj_type = 0U;
    uint16_t obj_ver = 0U;

    XDEBUG_DEFINE_FUNC_INFO("MFS_SERIALIZE_DeSerializeData");

    if (length >= MFS_SIZE_OF_NFF_OBJ_HEADER)
    {
        MFS_SERIALIZE_ReadUint32(buf, &totalBlockSize, &pos); /* get total size */

        if (totalBlockSize > length) /* check length to ensure we have all of it */
        {
            XDEBUG_ERR2_2("The length field in header (%d) doesn't match buffer length (%d)", totalBlockSize, length);
            status = MSM_MFS_STATUS_ERROR;
        }
        else /* get object type and version */
        {
            MFS_SERIALIZE_ReadUint16(buf, &obj_type, &pos);
            MFS_SERIALIZE_ReadUint16(buf, &obj_ver, &pos);
        }
    }
    else
    {
        XDEBUG_ERR2_1("The buffer length is too small (%d)", length);
        status = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = DeSerializeVfileData(buf, totalBlockSize, vfileData, &pos);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = DeSerializeShrecData(buf, totalBlockSize, shrecData, &pos);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = DeSerializeSegmentData(buf, totalBlockSize, segmentData, segmentNum, &pos);
    }

    return status;
}

SYSTEM_STATUS SerializeVfileData(uint8_t *buf, uint32_t size, const MFS_STORAGE_VFILE_DATA *vfileData, uint32_t *p_pos)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_ERROR;
    uint32_t start_pos = *p_pos;
    uint32_t pos = *p_pos;

    XDEBUG_DEFINE_FUNC_INFO("SerializeVfileData");

    if ((size - pos) >= (MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_VFILE_INFO))
    {
        MFS_SERIALIZE_WriteUint16(buf, 0U, &pos); /* Set block size to zero - update at end */

        MFS_SERIALIZE_WriteXI64(buf, &vfileData->vfileMdiStartTime, &pos);
        MFS_SERIALIZE_WriteXI64(buf, &vfileData->vfileMdiEndTime, &pos);
        MFS_SERIALIZE_WriteXI64(buf, &vfileData->vfileMdiStartBytes, &pos);
        MFS_SERIALIZE_WriteXI64(buf, &vfileData->vfileMdiEndBytes, &pos);

        /* don't export vfileStatus > MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED here
           unless OK to change to MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED on import for V1 compatibility */
        MFS_SERIALIZE_WriteUint32(buf, (uint32_t)vfileData->vfileStatus, &pos);  /* vfile status */

        if ((MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_VFILE_INFO) == (pos-start_pos)) /* check amount written is as expected */
        {
            MFS_SERIALIZE_WriteUint16(buf, (uint16_t)(pos-start_pos), &start_pos); /* Set vfile block size */

            *p_pos = pos;
            status = MSM_MFS_STATUS_OK;
        }
    }
    else
    {
        XDEBUG_ERR2_2("Buffer too small. Expected length is at least %d. Buffer size=%d", (MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_VFILE_INFO), (size - pos));
        status = MSM_MFS_STATUS_ERROR;
    }

    return status;
}

SYSTEM_STATUS DeSerializeVfileData(const uint8_t *buf, uint32_t size, MFS_STORAGE_VFILE_DATA *vfileData, uint32_t *p_pos)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    uint32_t start_pos = *p_pos;
    uint32_t pos = *p_pos;
    uint32_t val32;
    uint16_t blockSize = 0U;
    XDEBUG_DEFINE_FUNC_INFO("DeSerializeVfileData");

    /* clear struct - for unserialized fields */
    memset(vfileData, 0, sizeof(MFS_STORAGE_VFILE_DATA));

    if ((size - pos) >= MFS_SIZE_OF_BLOCK_SIZE)
    {
        MFS_SERIALIZE_ReadUint16(buf, &blockSize, &pos); /* get vfile block size */
    }
    else
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("Insufficient size=%d", (size - pos));
    }

    /* ensure section is at least as big as known section size and within the full buffer size */
    if (((uint32_t)blockSize >= (MFS_SIZE_OF_VFILE_INFO + MFS_SIZE_OF_BLOCK_SIZE)) && (((uint32_t)blockSize - MFS_SIZE_OF_BLOCK_SIZE) <= (size - pos)))
    {
        MFS_SERIALIZE_ReadXI64(buf, &vfileData->vfileMdiStartTime, &pos);
        MFS_SERIALIZE_ReadXI64(buf, &vfileData->vfileMdiEndTime, &pos);
        MFS_SERIALIZE_ReadXI64(buf, &vfileData->vfileMdiStartBytes, &pos);
        MFS_SERIALIZE_ReadXI64(buf, &vfileData->vfileMdiEndBytes, &pos);

        MFS_SERIALIZE_ReadUint32(buf, &val32, &pos); /* vfile status */
        vfileData->vfileStatus = (MFS_STORAGE_ENTITY_STATUS)val32; /* vfile status */

        /* only accept the vfileStatus if it is known otherwise change it to a default for compatibility */
        if (vfileData->vfileStatus >= MFS_STORAGE_ENTITY_STATUS_LAST)
        {
            XDEBUG_TRACE1_2("Vfile status=%d unknown, setting to not affected %d", vfileData->vfileStatus, MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED);
            vfileData->vfileStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;
        }

        /* update postion pointer past block size - even if more than we used  */
        *p_pos = start_pos + blockSize;
    }
    else
    {
        XDEBUG_ERR2_3("The vfile block header has unexpected length %d. Expected length is at least %d. Buffer size=%d",
            blockSize, MFS_SIZE_OF_VFILE_INFO + MFS_SIZE_OF_BLOCK_SIZE, size);

        status = MSM_MFS_STATUS_ERROR;
    }

    return status;
}


SYSTEM_STATUS SerializeShrecData(uint8_t *buf, uint32_t size, const MFS_STORAGE_SHREC_DATA *shrecData, uint32_t *p_pos)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_ERROR;
    uint32_t start_pos = *p_pos;
    uint32_t pos = *p_pos;

    XDEBUG_DEFINE_FUNC_INFO("SerializeShrecData");

    if ((size - pos) >= (MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_SHREC_INFO))
    {
        MFS_SERIALIZE_WriteUint16(buf, 0U, &pos); /* Set block size to zero - update at end */

        MFS_SERIALIZE_WriteXI64(buf, &shrecData->shrecMdiEndTime, &pos);
        MFS_SERIALIZE_WriteXI64(buf, &shrecData->shrecMdiEndBytes, &pos);

        /* don't export shrecStatus > MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED here
           unless OK to change to MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED on import for V1 compatibility */
        MFS_SERIALIZE_WriteUint32(buf, (uint32_t)shrecData->shrecStatus, &pos);  /* shrec status */

        /* don't export shrecType > MFS_SHREC_TYPE_BDL here unless OK to change to
           the default MFS_SHREC_TYPE_REGULAR on import for V1 compatibility */
        MFS_SERIALIZE_WriteUint32(buf, (uint32_t)shrecData->shrecType, &pos);  /* shrec type */

        if ((MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_SHREC_INFO) == (pos-start_pos)) /* check amount written is as expected */
        {
            MFS_SERIALIZE_WriteUint16(buf, (uint16_t)(pos-start_pos), &start_pos); /* Set shrec block size */

            *p_pos = pos;
            status = MSM_MFS_STATUS_OK;
        }
    }
    else
    {
        XDEBUG_ERR2_2("Buffer too small. Expected length is at least %d. Buffer size=%d", (MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_SHREC_INFO), (size - pos));
        status = MSM_MFS_STATUS_ERROR;
    }

    return status;
}

SYSTEM_STATUS DeSerializeShrecData(const uint8_t *buf, uint32_t size, MFS_STORAGE_SHREC_DATA *shrecData, uint32_t *p_pos)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    uint32_t start_pos = *p_pos;
    uint32_t pos = *p_pos;
    uint32_t val32;
    uint16_t blockSize = 0U;
    XDEBUG_DEFINE_FUNC_INFO("DeSerializeShrecData");

    /* clear struct - for unserialized fields */
    memset(shrecData, 0, sizeof(MFS_STORAGE_SHREC_DATA));

    if ((size - pos) >= MFS_SIZE_OF_BLOCK_SIZE)
    {
        MFS_SERIALIZE_ReadUint16(buf, &blockSize, &pos); /* get shrec block size */
    }
    else
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("Insufficient size=%d", (size - pos));
    }

    /* ensure section is at least as big as known section size and within the full buffer size */
    if (((uint32_t)blockSize >= (MFS_SIZE_OF_SHREC_INFO + MFS_SIZE_OF_BLOCK_SIZE)) && (((uint32_t)blockSize - MFS_SIZE_OF_BLOCK_SIZE) <= (size - pos)))
    {
        MFS_SERIALIZE_ReadXI64(buf, &shrecData->shrecMdiEndTime, &pos);
        MFS_SERIALIZE_ReadXI64(buf, &shrecData->shrecMdiEndBytes, &pos);

        MFS_SERIALIZE_ReadUint32(buf, &val32, &pos); /* shrec status */
        shrecData->shrecStatus = (MFS_STORAGE_ENTITY_STATUS)val32; /* shrec status */

        MFS_SERIALIZE_ReadUint32(buf, &val32, &pos); /* shrec type */
        shrecData->shrecType = (MFS_SHREC_TYPE)val32; /* shrec type */


        /* only accept the status if it is known otherwise change it to a default */
        if (shrecData->shrecStatus >= MFS_STORAGE_ENTITY_STATUS_LAST)
        {
            XDEBUG_TRACE1_2("Shrec status=%d unknown, setting to not affected %d", shrecData->shrecStatus, MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED);
            shrecData->shrecStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;
        }

        /* only accept the shrecType if it is known otherwise change it to regular as default */
        if (shrecData->shrecType >= MFS_SHREC_TYPE_LAST)
        {
            XDEBUG_TRACE1_2("Shrec type=%d unknown, setting to regular %d", shrecData->shrecType, MFS_SHREC_TYPE_REGULAR);
            shrecData->shrecType = MFS_SHREC_TYPE_REGULAR;
        }

        /* update postion pointer past block size - even if more than we used */
        *p_pos = start_pos + blockSize;
    }
    else
    {
        XDEBUG_ERR2_3("The shrec block header has unexpected length %d. Expected length is at least %d. Buffer size=%d",
            blockSize, MFS_SIZE_OF_SHREC_INFO + MFS_SIZE_OF_BLOCK_SIZE, size);

        status = MSM_MFS_STATUS_ERROR;
    }

    return status;
}


SYSTEM_STATUS SerializeSegmentData(uint8_t *buf, uint32_t size, const MFS_STORAGE_SHREC_SEGMENT_DATA *segmentData, int segNum, uint32_t *p_pos)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_ERROR;
    uint32_t start_pos = *p_pos;
    uint32_t pos = *p_pos;
    uint32_t expected_size = (MFS_SIZE_OF_BLOCK_SIZE + MFS_SIZE_OF_SEGMENT_INFO_HEADER + ((uint32_t)segNum * MFS_SIZE_OF_SEGMENT_INFO));
    int i;

    XDEBUG_DEFINE_FUNC_INFO("SerializeSegmentData");

    if ((size - pos) >= expected_size)
    {
        MFS_SERIALIZE_WriteUint16(buf, 0U, &pos); /* Set block size to zero - update at end */
        MFS_SERIALIZE_WriteUint16(buf, (uint16_t)segNum, &pos); /* Set num segs */

        for (i=0; i<segNum; i++)
        {
            MFS_SERIALIZE_WriteXI64(buf, &segmentData[i].segStartTime, &pos);
            MFS_SERIALIZE_WriteXI64(buf, &segmentData[i].segEndTime, &pos);
            MFS_SERIALIZE_WriteXI64(buf, &segmentData[i].segStartBytes, &pos);
            MFS_SERIALIZE_WriteXI64(buf, &segmentData[i].segEndBytes, &pos);
        }

        if (expected_size == (pos-start_pos)) /* check amount written is as expected */
        {
            MFS_SERIALIZE_WriteUint16(buf, (uint16_t)(pos-start_pos), &start_pos); /* Set shrec block size */

            *p_pos = pos;
            status = MSM_MFS_STATUS_OK;
        }
    }
    else
    {
        XDEBUG_ERR2_2("Buffer too small. Expected length is at least %d. Buffer size=%d", expected_size, (size - pos));
        status = MSM_MFS_STATUS_ERROR;
    }

    return status;
}

SYSTEM_STATUS DeSerializeSegmentData(const uint8_t *buf, uint32_t size, MFS_STORAGE_SHREC_SEGMENT_DATA **segmentData, int *segNum, uint32_t *p_pos)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    uint32_t start_pos = *p_pos;
    uint32_t pos = *p_pos;
    uint32_t num_segs = 0U;
    MFS_STORAGE_SHREC_SEGMENT_DATA *p_segData = NULL;
    uint32_t i;
    uint16_t blockSize;
    uint16_t val16;

    XDEBUG_DEFINE_FUNC_INFO("DeSerializeSegmentData");


    if ((size - pos) >= MFS_SIZE_OF_BLOCK_SIZE)
    {
        MFS_SERIALIZE_ReadUint16(buf, &blockSize, &pos); /* get segment block size */
    }
    else
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("Insufficient size=%d", (size - pos));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (((size - pos) >= MFS_SIZE_OF_SEGMENT_INFO_HEADER) && (blockSize >= MFS_SIZE_OF_SEGMENT_INFO_HEADER))
        {
            MFS_SERIALIZE_ReadUint16(buf, &val16, &pos); /* get num segments */
            num_segs = val16;
        }
        else
        {
            status = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("Insufficient size=%d", (size - pos));
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if ((num_segs * MFS_SIZE_OF_SEGMENT_INFO) > (((uint32_t)blockSize - MFS_SIZE_OF_BLOCK_SIZE) - MFS_SIZE_OF_SEGMENT_INFO_HEADER))
        {
            XDEBUG_ERR2_2("The segment header has unexpected num=%d length=%d", num_segs, blockSize);
            status = MSM_MFS_STATUS_ERROR;
        }
        else if ((size - pos) < (num_segs * MFS_SIZE_OF_SEGMENT_INFO))
        {
            XDEBUG_ERR2_2("The segment header has unexpected num=%d bufsize=%d", num_segs, (size - pos));
            status = MSM_MFS_STATUS_ERROR;
        }
        else
        {
            /* nothing else */
        }
    }


    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSMemAlloc((XULONG)num_segs * sizeof(MFS_STORAGE_SHREC_SEGMENT_DATA), (void**)&p_segData);
        XDEBUG_IF_ERROR_1(status, "MFSMemAlloc failed to allocate MFS_STORAGE_SHREC_SEGMENT_DATA buffer of length=%d", *segNum);
    }


    for (i=0U; (i<num_segs) && SYSTEM_STATUS_IS_OK(status); i++)
    {
        if ((size - pos) >= MFS_SIZE_OF_SEGMENT_INFO)
        {
            /* clear struct - for unserialized fields */
            memset(&p_segData[i], 0, sizeof(MFS_STORAGE_SHREC_SEGMENT_DATA));

            MFS_SERIALIZE_ReadXI64(buf, &p_segData[i].segStartTime, &pos);
            MFS_SERIALIZE_ReadXI64(buf, &p_segData[i].segEndTime, &pos);
            MFS_SERIALIZE_ReadXI64(buf, &p_segData[i].segStartBytes, &pos);
            MFS_SERIALIZE_ReadXI64(buf, &p_segData[i].segEndBytes, &pos);
        }
        else
        {
            status = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_2("Insufficient size=%d seg=i", (size - pos), i);
            break;
        }

    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        *segNum = (int)num_segs;
        *segmentData = p_segData;

        /* update postion pointer past block size - even if more than we used */
        *p_pos = start_pos + blockSize;
    }
    else if (NULL != p_segData)
    {
        MFSMemFree((void**)(&p_segData));
    }
    else
    {
        /* nothing else */
    }

    return status;
}







