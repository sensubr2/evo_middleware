/******************************************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2025                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : PMM Stub
 *  File Name             : pmmserver.h
 *  Author                : Copilot
 *  Originated            :
 *
 *  Description           : I/f between the client(EPG/ITV/BROWSER/NF/QT)
 *                          and server for PMM.
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef _PMM_SERVER_H_
#define _PMM_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIPMMControlCEScheduleReboot_Stub
 *  Description : Refer ENGAPIPMMControlCEScheduleReboot
 *
 *  Parameters  : _in_ uint32_t msg_id - Message ID
                  _in_ uint8_t *pl - payload
                  _in_ uint32_t pl_sz - payload size
                  _in_ IPCUtil_Message *msg
 *  Returns     : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS ENGAPIPMMControlCEScheduleReboot_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg);

#endif /* _PMM_SERVER_H_ */
