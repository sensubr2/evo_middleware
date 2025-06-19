/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef PORT_MNGR_H_
#define PORT_MNGR_H_

typedef void (* RNC_NETWORK_MNGR_LISTENER_CB) (	void *data, size_t len );
#define RNC_NETWORK_MNGR_LISTENER_CB_NULL ((RNC_NETWORK_MNGR_LISTENER_CB)NULL)

RNC_MSG_STAT RNC_NETWORK_MNGR_Init(RNC_NETWORK_MNGR_LISTENER_CB cb, uint16_t udpInternalPort);
RNC_MSG_STAT RNC_NETWORK_MNGR_Term(void);

RNC_MSG_STAT RNC_NETWORK_MNGR_SetCpeId(uint32_t cpe_id);

#endif /* PORT_MNGR_H_ */

