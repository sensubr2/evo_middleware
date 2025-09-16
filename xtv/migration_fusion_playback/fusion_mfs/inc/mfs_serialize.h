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

#ifndef MFS_SERIALIZE_H__
#define MFS_SERIALIZE_H__

/** @brief Serialize shrec, vfile and segment data.
 *
 *  @param[in] vfileData The vfile data
 *  @param[in] shrecData The shrec data
 *  @param[in] segmentData The shrec segments
 *  @param[in] segmentNum number of segments in the array of segments.
 *  @param[out] buf The buffer for serialized data
 *  @param[out] length The length of the allocated buffer
 *
 *  @returns status code
 */
SYSTEM_STATUS MFS_SERIALIZE_SerializeData(const MFS_STORAGE_VFILE_DATA *vfileData, const MFS_STORAGE_SHREC_DATA *shrecData, const MFS_STORAGE_SHREC_SEGMENT_DATA *segmentData, int segmentNum, uint8_t **buf, uint32_t *length);


/** @brief Deserialize shrec, vfile and segment data.
 *
 *  @param[in] buf The buffer for serialized data
 *  @param[in] length The length of the allocated buffer
 *  @param[out] vfileData The vfile data
 *  @param[out] shrecData The shrec data
 *  @param[out] segmentData The shrec segments
 *  @param[out] segmentNum number of segments in the array of segments.
 *
 *  @returns status code
 */
SYSTEM_STATUS MFS_SERIALIZE_DeSerializeData(const uint8_t *buf, uint32_t length, MFS_STORAGE_VFILE_DATA *vfileData, MFS_STORAGE_SHREC_DATA *shrecData, MFS_STORAGE_SHREC_SEGMENT_DATA **segmentData, int *segmentNum);


#endif
