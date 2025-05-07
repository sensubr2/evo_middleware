#ifndef __CAPTRANS_DECODE_H__
#define __CAPTRANS_DECODE_H__

#include "captrans_output.h"

typedef CAPTRANS_Handle CAPTRANS_DECODER_Handle;

/*===========================================================================*/
/**  @brief A callback function, supplied to CAPTRANS decoders, called when
  *  a decoder wishes to output a cue. A decoder may call this function twice,
  *  initially with valid_end_time set to false to indicate a pending cue with no
  *  valid end time, and later set to true to complete posting the cue.
  *  Control may output the cue whilst it is still pending if the stream time
  *  becomes too close to the current STC.
  *
  *  @param[in] control_handle  - the handle of the control job to post to
  *  @param[in] cue_handle      - the handle of the cue to post.
  *                                 If cue_handle = CAPTRANS_HANDLE_INVALID
  *                                 all pending cues are reparsed
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
typedef SYSTEM_STATUS (*CAPTRANS_DECODE_PostCue_func)(CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_OUTPUT_CueHandle cue_handle);

#endif /*__CAPTRANS_DECODE_H__*/

