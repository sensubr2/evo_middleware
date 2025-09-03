/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 19
*/

/*
FOS header file for the raw sockets helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XRAWSOCK_H__
#define __NDS_OSI_XRAWSOCK_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <nds/xnet.h>

/* Definitions and types. */
/* Operation Code definitions. */
#define XNET_OPCODE_CMP_W_ABS_EQ      (0x00000001U)
#define XNET_OPCODE_CMP_HW_ABS_EQ     (0x00000002U)
#define XNET_OPCODE_CMP_B_ABS_EQ      (0x00000003U)
#define XNET_OPCODE_CMP_W_ABS_GT      (0x00000004U)
#define XNET_OPCODE_CMP_HW_ABS_GT     (0x00000005U)
#define XNET_OPCODE_CMP_B_ABS_GT      (0x00000006U)
#define XNET_OPCODE_CMP_W_ABS_GE      (0x00000007U)
#define XNET_OPCODE_CMP_HW_ABS_GE     (0x00000008U)
#define XNET_OPCODE_CMP_B_ABS_GE      (0x00000009U)
#define XNET_OPCODE_MASK_W_ABS        (0x00000010U)
#define XNET_OPCODE_MASK_HW_ABS       (0x00000011U)
#define XNET_OPCODE_MASK_B_ABS        (0x00000012U)
#define XNET_OPCODE_LOADX_W           (0x00000013U)
#define XNET_OPCODE_LOADX_HW          (0x00000014U)
#define XNET_OPCODE_LOADX_B           (0x00000015U)
#define XNET_OPCODE_LOADX_IP_HDLEN    (0x00000016U)
#define XNET_OPCODE_LOADX_CONST       (0x00000017U)
#define XNET_OPCODE_LOADX_LEN         (0x00000018U)
#define XNET_OPCODE_CMP_W_IND_EQ      (0x00000019U)
#define XNET_OPCODE_CMP_HW_IND_EQ     (0x00000020U)
#define XNET_OPCODE_CMP_B_IND_EQ      (0x00000021U)
#define XNET_OPCODE_CMP_W_IND_GT      (0x00000022U)
#define XNET_OPCODE_CMP_HW_IND_GT     (0x00000023U)
#define XNET_OPCODE_CMP_B_IND_GT      (0x00000024U)
#define XNET_OPCODE_CMP_W_IND_GE      (0x00000025U)
#define XNET_OPCODE_CMP_HW_IND_GE     (0x00000026U)
#define XNET_OPCODE_CMP_B_IND_GE      (0x00000027U)
#define XNET_OPCODE_MASK_W_IND        (0x00000028U)
#define XNET_OPCODE_MASK_HW_IND       (0x00000029U)
#define XNET_OPCODE_MASK_B_IND        (0x00000030U)
#define XNET_OPCODE_ACCEPT_PACKET     (0x00000031U)
#define XNET_OPCODE_REJECT_PACKET     (0x00000032U)

/* XNetInstruction structure */
typedef struct XNetInstruction_cdi
{
    uint32_t  operationCode;
    uint32_t  operand1;
    uint32_t  operand2;
    uint8_t   jumpTrue;
    uint8_t   jumpFalse;
} XNetInstruction;

/* XNetFilterSettings structure */
typedef struct XNetFilterSettings_cdi
{
    uint32_t         numInstructions;
    XNetInstruction  *instructions;
} XNetFilterSettings;

int xnet_create_raw_socket(const XNetIfName ifName,
                           const uint32_t flags,
                           const XNetFilterSettings * const socketFilter);

void xnet_close_raw_socket(const int sock);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XRAWSOCK_H__ */
/* End of File. */
