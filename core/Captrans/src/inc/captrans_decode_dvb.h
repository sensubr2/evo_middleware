#ifndef __CAPTRANS_DECODE_DVB_h__
#define __CAPTRANS_DECODE_DVB_h__

#include "systemobject.h"
#include "systemobject_sti.h"
#include "captrans_private_common.h"
#include "clocksync.h"
#include "captrans_decode.h"
#include "captrans_output.h"

/*===========================================================================*/
/**  @brief Create a new decode context.
  *
  *  @param[out] decode - returns decode handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_New(CAPTRANS_DECODER_Handle *decode);

/*===========================================================================*/
/**  @brief Deletes a decode context.
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_Delete(CAPTRANS_DECODER_Handle decode);

/*===========================================================================*/
/**  @brief Initializes a decode context.
  *
  *  @param[in] decode          - decode handle of context
  *  @param[in] output_handle   - handle of output content
  *  @param[in] sti_handle      - STI System object containing decoder config
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_Init(CAPTRANS_DECODER_Handle decode, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_DECODE_PostCue_func post_cue, SYSTEMOBJECT_HANDLE sti_handle);

/*===========================================================================*/
/**  @brief Terminates a decode context. The decode should output any
  *  pending data at this point
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_Term(CAPTRANS_DECODER_Handle decode);

/*===========================================================================*/
/**  @brief Decodes a section of data
  *
  *  @param[in] decode      - decode handle of context
  *  @param[in] pts         - presentation time stamp associated with data
  *  @param[in] data        - data to decode
  *  @param[in] data_length - the number of bytes that are ready for reading from the
  *             transfer buffer
  *  @param[in] aux_data - a bitfield that contains the data_complete and
  *             reset_occurred flags
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data);


/*===========================================================================*/
/**  @brief Resets the Cue Count and resets all the page attributes.
  *
  *  @param[in] decoder_handle      - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_ResetCueCount(CAPTRANS_DECODER_Handle decoder_handle);

#endif /*__CAPTRANS_DECODE_DVB_h__*/


