/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPTRANS_PES_H_
#define CAPTRANS_PES_H_

#include "svm_captrans_esdecode.h"
#include "captrans_private_common.h"
#include "captrans_control.h"

#define CAPTRANS_NO_PTS_PRESENT                 0x800U       /* Signal to show no PTS present */
#define CAPTRANS_STC_HIGH                       0xffffffffU  /* high value used if stream time not set 
                                                                as returned by MPMb but set explicitly in CAPTRANS */
#define CAPTRANS_STC_NOT_DECODING               0x12345678U  /* value used before start decoding 
                                                                never returned as an actual STC */
#define CAPTRANS_STC_DECODING                   0U           /* value used on next high value to show 
                                                                STC should be available */

/**
 * @defgroup CAPTRANS_INPUT_IF_Methods CAPTRANS PES Method Prototypes
 * @ingroup MediaServices
 * @{
 */

SYSTEM_STATUS CAPTRANS_INPUT_STC_Init(void);
SYSTEM_STATUS CAPTRANS_INPUT_STC_Term(void);

/*===========================================================================*/
/**  @brief Processes a PES packet by first linearising it, if necessary, and
  *  then moving the incoming buffer read pointer past the end of the packet.
  *  Further processing is then optionally carried out if either vbi insertion
  *  or caption delivery is enabled.
  *
  *  @param[in, out] job - the job whose buffer conatins the packet.
  *  @param[in]  packet_size - the size of the packet.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK if the linearisation fails.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_ProcessPacket( CAPTRANS_INPUT_EsDecode_JOB *job,
                                            uint32_t packet_size,
                                            ClockValue pts);

/*===========================================================================*/
/**  @brief Examines the incoming data buffer of the supplied
  *  CAPTRANS_INPUT_EsDecode_JOB to see if it contains a complete pes packet. If it
  *  does, then several other parameters are extracted.
  *
  *  @param[in]  job - the job whose buffer is to be examined.
  *  @param[out] reset_needed - true if it can be be established that the data
  *              pointed to in the buffer is not a valid PES packet header.
  *  @param[out] subtitle_stream - true if the stream id is 0xbd, i.e. the
  *              packet contains subtitle data.
  *  @param[out] pts - the pts contained in the packet. Only valid if packet is
  *              complete.
  *  @param[out] next_read_pos - the position of the start of the next packet.
  *
  *  @return true if the job's incoming data buffer contains a complete packet
  *          with a valid header.
  *  @return false if it does not.
  */
/*===========================================================================*/
bool CAPTRANS_INPUT_CheckIfPacketComplete(  const CAPTRANS_INPUT_EsDecode_JOB *job,
                                            bool *reset_needed,
                                            bool *subtitle_stream,
                                            ClockValue *pts,
                                            uint32_t *packet_size,
                                            uint32_t *pes_header_length);

/*===========================================================================*/
/**  @brief Fills the entries in the Stc array created before start decoding
  *
  *  @param[in] job - contains the job handle.
  */
/*===========================================================================*/
void CAPTRANS_INPUT_AssignStcTimes(const CAPTRANS_INPUT_EsDecode_JOB *job);

/*===========================================================================*/
/**  @brief Creates the dynamic buffer for STC array
  *
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_AllocateStcArray(void);


/*===========================================================================*/
/**  @brief Free the dynamic buffer for STC array
  *
  */
/*===========================================================================*/
void CAPTRANS_INPUT_FreeStcArray(void);

/* @} */

#endif

