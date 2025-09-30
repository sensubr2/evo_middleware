/*
		Copyright (c) NDS Limited 2013

		P R O P R I E T A R Y & C O N F I D E N T I A L

		The copyright of this code and related documentation together with
		any other associated intellectual property rights are vested in
		NDS Limited and may not be used except in accordance with the terms
		of the licence that you have entered into with NDS Limited.
		Use of this material without an express licence from NDS Limited
		shall be an infringement of copyright and any other intellectual
		property rights that may be incorporated with this material.
*/

#ifndef _FTF_H_
#define _FTF_H_

#include "pan_mt.h"

typedef struct FTF_DATA_Tag {
	/* external data, transfered to MW */
	PAN_FT_DATA_t panFt;
	/* internal, is not part of PAN_FT_DATA_t in libpan.h, but is kept in DB, needed for cwmp */
	char* commandKey;
	time_t plannedStartTime;
	time_t started;
	time_t ended;
	PAN_FT_STATUS_t transferStatus;
	PAN_STAT failureReason;
	char* errorMessage;
	/* Transient, do not persist */
	PAN_MT_DELAYED_CALL_H delayHandle;
	bool isToNotify;
} FTF_DATA_t;

typedef void (*FTF_CompleteListener_t)(FTF_DATA_t *t, uint32_t user_tag);

FTF_DATA_t* FTF_DATA_alloc(void);
void FTF_DATA_free(FTF_DATA_t* ftData);

/** @brief Register file transfer complete listener.
  * Note: for now, there can be only one.
  * @param[in] listener - the listener.
  * @param[in] user_tag - will be passed to the listener.
  * @retval PAN_STATUS_OK on success
  * @retval other if other error
  */
SYSTEM_STATUS FTF_RegisterCompleteListener(FTF_CompleteListener_t listener, uint32_t user_tag);
void FTF_UnregisterCompleteListener(FTF_CompleteListener_t listener);

/** @brief Request FTF to start Upload/Download.
  *
  * @param[in] ftData - the data struct of the details needed for the Upload/Download. Ownership will be transfered fo FTF, even in case of failure.
  * @param[in] delaySeconds - how many seconds to wait before starting Upload/Download.
  * @retval PAN_STATUS_OK on success
  * @retval other if other error
  */
SYSTEM_STATUS FTF_FT_Start(FTF_DATA_t** ftData, uint32_t delaySeconds);

SYSTEM_STATUS FTF_init(void);
void FTF_term(void);



#endif /* _FTF_H_ */
