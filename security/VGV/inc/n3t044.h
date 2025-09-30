/******************************************************************************/
/* N3T044.H                                                                   */
/* --------                                                                   */
/* Verifier Fingerprint API                                                   */
/* All functions and data types in this file are intended to support          */
/* N3-T044 interface between the Verifier and the IRD Core.                   */
/*                                                                            */
/******************************************************************************/

#ifndef H_N3T044
#define H_N3T044

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */

#include "ndstypes.h"

/* -------------------------------------------------------------------------- */

#define FP_OVERT  0
#define FP_COVERT 1

typedef enum {
	DISPLAY_EXPIRED = 0,
	INVALID_PARAMETERS
} REASON;

NDS_STATUS DisplayFingerprint (NDS_BYTE fingerprint_type, NDS_BYTE *fp_params);
NDS_STATUS CancelFingerprint (void);
NDS_STATUS FingerprintCanceled (REASON reason);
NDS_STATUS GetFingerprintDelay (NDS_BYTE algorithm_id, NDS_USHORT *delay);
void GetFrameTime (NDS_BYTE *frame_time);

/******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif	/* #ifndef H_N3T044 */

