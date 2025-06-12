/**
 * @file       xrawsock.h 
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       Ip raw socket interface 
 */

#ifndef _NDS_XRAWSOCK_H_
#define _NDS_XRAWSOCK_H_
/**
 * @mainpage IP_RAWSOCK 
 * 
 * IP_RAWSOCK Header File
 * The functions allow the client to be able to
 * send and receive packets directly to the network interface driver. 
 * The layer 2 raw socket mechanism allows the exchange of packets 
 * over the network bypassing the TCP/IP stack processing. The network
 * header file xnet.h should also be included along with this header file.
 *
 **/

#ifndef _NDS_XNET_H_
#error "You have to include xnet.h in your .c file!"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

/* Posix headers */
#include <stdint.h>

/*Opcodes for specifying the operation for the Packet Virtual Machine*/

/*Compare a word at an absolute offset in the packet data with a value 
  and determine whether they are equal. */
#define XNET_OPCODE_CMP_W_ABS_EQ (0x00000001U)
/*Compare a half-word at an absolute offset in the packet data with a value 
  and determine whether they are equal. */
#define XNET_OPCODE_CMP_HW_ABS_EQ (0x00000002U)
/*Compare a byte at an absolute offset in the packet data with a value
  and determine whether they are equal. */
#define XNET_OPCODE_CMP_B_ABS_EQ (0x00000003U)
/*Compare a word at an absolute offset in the packet data with a value
  and determine whether the packet data is greater than the value. */
#define XNET_OPCODE_CMP_W_ABS_GT (0x00000004U)
/*Compare a half-word at an absolute offset in the packet data with a value
  and determine whether the packet data is greater than the value. */
#define XNET_OPCODE_CMP_HW_ABS_GT (0x00000005U)
/*Compare a byte at an absolute offset in the packet data with a value
  and determine whether the packet data is greater than the value. */
#define XNET_OPCODE_CMP_B_ABS_GT (0x00000006U)
/*Compare a word at an absolute offset in the packet data with a value
  and determine whether the packet data is greater than or equal to the value. */
#define XNET_OPCODE_CMP_W_ABS_GE (0x00000007U)
/*Compare a half-word at an absolute offset in the packet data with a value 
  and determine whether the packet data is greater than or equal to the value. */
#define XNET_OPCODE_CMP_HW_ABS_GE (0x00000008U)
/*Compare a byte at an absolute offset in the packet data with a value 
  and determine whether the packet data is greater than or equal to the value. */
#define XNET_OPCODE_CMP_B_ABS_GE (0x00000009U)
/*Perform a logical AND operation between a word at an absolute offset in the
  packet data and a mask, then compare the result to zero. */
#define XNET_OPCODE_MASK_W_ABS (0x00000010U)
/*Perform a logical AND operation between a half-word at an absolute offset in
  the packet data and a mask, then compare the result to zero. */
#define XNET_OPCODE_MASK_HW_ABS (0x00000011U)
/*Perform a logical AND operation between a byte at an absolute offset in the
  packet data and a mask, then compare the result to zero. */
#define XNET_OPCODE_MASK_B_ABS (0x00000012U)
/*Load the index register with a word from the packet data.*/ 
#define XNET_OPCODE_LOADX_W (0x00000013U)
/*Load the index register with a half-word from the packet data.*/
#define XNET_OPCODE_LOADX_HW (0x00000014U)
/*Load the index register with a byte from the packet data. */
#define XNET_OPCODE_LOADX_B (0x00000015U)
/*Load the index register with IP header length of the packet.*/
#define XNET_OPCODE_LOADX_IP_HDLEN (0x00000016U)
/*Load the index register with a constant value. */
#define XNET_OPCODE_LOADX_CONST (0x00000017U)
/*Load the index register with the packet length. */
#define XNET_OPCODE_LOADX_LEN (0x00000018U)
/*Compare a word at a relative offset in the packet data with a value and 
  determine whether they are equal. */
#define XNET_OPCODE_CMP_W_IND_EQ (0x00000019U)
/*Compare a half-word at a relative offset in the packet data with a value and
  determine whether they are equal. */
#define XNET_OPCODE_CMP_HW_IND_EQ (0x00000020U)
/*Compare a byte at a relative offset in the packet data with a value and 
  determine whether they are equal. */
#define XNET_OPCODE_CMP_B_IND_EQ (0x00000021U)
/*Compare a word at a relative offset in the packet data with a value and
  determine whether the packet data is greater than the value. */
#define XNET_OPCODE_CMP_W_IND_GT (0x00000022U)
/*Compare a half-word at a relative offset in the packet data with a value
  and determine whether the packet data is greater than the value. */
#define XNET_OPCODE_CMP_HW_IND_GT (0x00000023U)
/*Compare a byte at a relative offset in the packet data with a value and
  determine whether the packet data is greater than the value. */
#define XNET_OPCODE_CMP_B_IND_GT (0x00000024U)
/*Compare a word at a relative offset in the packet data with a value and
  determine whether the packet data is greater than or equal to the value. */
#define XNET_OPCODE_CMP_W_IND_GE (0x00000025U)
/*Compare a half-word at a relative offset in the packet data with a value 
  and determine whether the packet data is greater than or equal to the value.*/
#define XNET_OPCODE_CMP_HW_IND_GE (0x00000026U)
/*Compare a byte at a relative offset in the packet data with a value and 
  determine whether the packet data is greater than or equal to the value. */
#define XNET_OPCODE_CMP_B_IND_GE (0x00000027U)
/*Perform a logical AND operation between a word at a relative offset in the
  packet data and a mask, then compare the result to zero. */
#define XNET_OPCODE_MASK_W_IND (0x00000028U)
/*Perform a logical AND operation between a half-word at a relative offset in 
  the packet data and a mask, then compare the result to zero. */
#define XNET_OPCODE_MASK_HW_IND (0x00000029U)
/*Perform a logical AND operation between a byte at a relative offset in the
  packet data and a mask, then compare the result to zero. */
#define XNET_OPCODE_MASK_B_IND (0x00000030U)
/*Accept the whole packet. */
#define XNET_OPCODE_ACCEPT_PACKET (0x00000031U)
/*Reject the packet. */
#define XNET_OPCODE_REJECT_PACKET (0x00000032U)

/*!
 *@brief
 * XNetInstruction structure defines a filter instruction to be applied by the 
 * virtual machine when receiving packets on a raw socket.
 * Structure XNetInstruction members
 * Member          Type         USE
 * operationCode   uint32_t     The operation code of the filter instruction. One
 * 				of the XNET_OPCODE_* constants. This value shall
 *				be specified in network byte order.
 * operand1        uint32_t     The value of the first operand for this operation 
 *				code, if applicable for the specified filter 
 *				instruction. If the size of the operand is less 
 *				than the size of this field, then the least 
 *                              significant byte(s) shall be used for the operand
 *                              and the high bytes shall be zero. This value shall
 *                              be specified in network byte order. If the specified
 *                              filter instruction does not require this field, any 
 *                              value here shall be ignored by the virtual machine. 
 * operand2        uint32_t     The value of the second operand for this operation 
 *                              code, if applicable for the specified filter 
 *                       	instruction.If the size of the operand is less than
 *                              the size of this field, then the least significant
 *                              byte(s) shall be used for the operand and the high
 *                              bytes shall be zero. This value shall be specified 
 *                              in network byte order. If the specified filter
 *                              instruction does not require this field, any value
 *                              here shall be ignored by the virtual machine.
 * jumpTrue         uint8_t     The number of filter instructions to skip if filter
 *                              instruction test result is true, if applicable for
 *                              the specified filter instruction.If the specified 
 *                              filter instruction does not require this field, any
 *                              value here shall be ignored by the virtual machine.
 * jumpFalse        uint8_t     The number of filter instructions to skip if test 
 *				result is false if applicable for the specified 
 *                              filter instruction. If the specified filter 
 *                              instruction does not require this field, any value
 *                              here shall be ignored by the virtual machine.
 */
typedef struct
{
	uint32_t operationCode;
	uint32_t operand1;
	uint32_t operand2;
	uint8_t jumpTrue;
	uint8_t jumpFalse;
} XNetInstruction;

/*!
 *@brief
 *  XNetFilterSettings structure holds the sequence of virtual machine the instructions
 * used to filter the incoming packets.
 * Member          Type            USE
 * numInstructions uint32_t        The number of filter instructions in the filter sequence.
 *                                 A value of 0 indicates that no filtering is to be applied.
 * in structions   XNetInstruction A pointer to an array of filter instructions to be applied
 *                                 to the incoming packets by the virtual machine.
 */
typedef struct{
	uint32_t numInstructions;
	XNetInstruction *instructions;	
}XNetFilterSettings;


/*!
 *@brief
 *  xnet_create_raw_socket creates a raw network socket that bypasses the TCP/IP stack. 
 * Prerequisites: The API library has been initialised. 
 * Parameter    Type                 Direction    Description
 * ifName       XNetIfName           Input        The name of the interface associated with the
 *						  raw socket.
 * flags        uint32_t             Input        The POSIX flags to be applied to the socket. 
 *                                                This value shall be zero or O_NONBLOCK.
 * socketFilter XNetFilterSettings*  Input        A pointer to the filter parameters to be 
 *                                                applied to incoming packets on this socket.
 */
int xnet_create_raw_socket(
		const XNetIfName ifName,
		const uint32_t flags,
		const XNetFilterSettings *const socketFilter);

/*!
 *@brief
 *  xnet_close_raw_socket closes a raw socket and release any resources. 
 * Prerequisites : The API library has been initialised. The socket has previously been created
 * by a call to xnet_create_raw_socket. 
 * Parameter    Type                  Direction   Description
 * socket       int                   Input       The raw socket to be closed.
 */
void xnet_close_raw_socket(const int sock);

#ifdef __cplusplus
};
#endif

#endif  /*_NDS_XRAWSOCK_H_*/
