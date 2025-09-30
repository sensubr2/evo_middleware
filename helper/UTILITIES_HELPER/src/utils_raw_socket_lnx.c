/**
 * @file    utils_raw_socket_lnx.c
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
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 *
 */
#include <stdlib.h>
#include <poll.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <linux/filter.h>
#include <sys/ioctl.h>

/*MSCQ1755201 : Compilation errors because of off64_t not defined in utils_large_file_handling_lnx.c*/ 
#ifndef _BSD_SOURCE
#define _BSD_SOURCE 
#endif

#ifndef __USE_MISC
#define __USE_MISC
#endif


/* helpers include */
#include <nds/xnet.h>
#include <nds/xrawsock.h>

/* private include */
#include <utils_priv_int.h>


/*****************************************************************************/
/*** D E F I N I T I O N S ********************************************************/
/*****************************************************************************/

static char osi_util_calcJumpLocations( struct sock_filter *BPFCode, const XNetInstruction *xnetInstr);
static char osi_util_addBPFCodetoFilter(  const struct sock_filter * const BPFCode, struct sock_filter ** BPFfilter,int * noOfBPFs);
static int osi_util_bindRawSocketToInterface(const char *const ifName, int rawsock, int protocol);

/** @name DEFINITIONS FOR RAWSOCKETS 
 */
/*@{*/
/*
 * Macros for filter block array initializers similar to one present in "linux/filter.h".
 */

#define UTIL_BPF_STMT(BPFCode,code1,operand) \
	(BPFCode).code = (code1);	 \
(BPFCode).jt=0;(BPFCode).jf=0; \
(BPFCode).k = (operand); 

#define UTIL_BPF_JUMP(BPFCode,code1,operand,jt1,jf1,xnetInstr) \
	(BPFCode).code = (code1);(BPFCode).jt=(jt1); \
(BPFCode).jf=(jf1); (BPFCode).k = (operand);/*Compute next jump location*/ \
if((status = osi_util_calcJumpLocations(&(BPFCode),(xnetInstr))) < 0){\
OSI_UTILITIES_ERROR(("\n osi_util_calcJumpLocations failed"));break;}


/*
 * Macro for adding the filter code 
 */
#define ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs) \
	if ( (status = osi_util_addBPFCodetoFilter(&(BPFCode),&((BPFilter)->filter),&(noOfBPFs))) < 0 ) \
{\
	OSI_UTILITIES_ERROR(("\n osi_util_addBPFCodetoFilter Failed"));\
	break;\
}

/*@}*/

/**@name DEFINITIONS FOR FUNCTION RETURN VALUES
 * Definitions for function return values
 */
/*@{*/
#define OSI_UTIL_FAILURE (-1)
#define OSI_UTIL_SUCCESS (0)
/*@}*/


/**@name DEFINITIONS FOR BPF TO REJECT ALL PACKETS 
 * Definitions for BPF code with rejects all packet 
 */
/*@{*/
#define BPF_REJECT_ALL_PACKETS BPF_STMT((uint32_t) BPF_RET | (uint32_t) BPF_K, 0)
/*@}*/

/********************************************************************************/
/*** P R I V A T E   F U N C T I O N S ****************************************/
/********************************************************************************/

/*!
 *@brief
 *  osi_util_addBPFCodetoFilter add the BPF Code to the complete filter. 
 * Parameter    Type                 Direction    Description
 * BPFCode	sockFilter              Input     The BPF Code to be added to the filter
 * BPFilter	sock_fprog		Output 	  The Linux BPF filter to be updated. 
 * noOfBPFs	int			Output    Counter to be incremented on successful
 *						  addition. 
 */
static char osi_util_addBPFCodetoFilter( const struct sock_filter * const BPFCode, struct sock_filter ** BPFfilter,int * noOfBPFs)
{

	OSI_UTILITIES_ENTER();
	char retVal = OSI_UTIL_FAILURE;
	
	*BPFfilter = (struct sock_filter*)realloc(*BPFfilter,(*noOfBPFs + 1) * sizeof(struct sock_filter));
	if (*BPFfilter == NULL)
	{
		OSI_UTILITIES_ERROR(("\n Could not allocate required Memory. errno = %d \n",errno));
		OSI_UTILITIES_EXIT(retVal);
	}

	(*BPFfilter)[*noOfBPFs] = *BPFCode;
	(*noOfBPFs)++;

	retVal = OSI_UTIL_SUCCESS;
	OSI_UTILITIES_EXIT(retVal);
}

/*!
 *@brief
 *  osi_util_opcodeGetNumJumps returns the corresponding number of linux BPF jumps for  
 *  the Xnet filter operation code.
 * Parameter    Type                 Direction    Description
 * operationCode uint32_t             Input       The Xnet filter operation code.
 */
static int8_t osi_util_opcodeGetNumJumps(uint32_t operationCode)
{
	switch(operationCode)
	{
		case XNET_OPCODE_MASK_W_ABS:
		case XNET_OPCODE_MASK_HW_ABS:
		case XNET_OPCODE_MASK_B_ABS:
		case XNET_OPCODE_MASK_W_IND:
		case XNET_OPCODE_MASK_HW_IND:
		case XNET_OPCODE_MASK_B_IND:
			return 3;
		case XNET_OPCODE_CMP_W_ABS_EQ:
		case XNET_OPCODE_CMP_HW_ABS_EQ:
		case XNET_OPCODE_CMP_B_ABS_EQ:
		case XNET_OPCODE_CMP_W_ABS_GT:
		case XNET_OPCODE_CMP_HW_ABS_GT:
		case XNET_OPCODE_CMP_B_ABS_GT:
		case XNET_OPCODE_CMP_W_ABS_GE:
		case XNET_OPCODE_CMP_HW_ABS_GE:
		case XNET_OPCODE_CMP_B_ABS_GE:
		case XNET_OPCODE_CMP_W_IND_EQ:
		case XNET_OPCODE_CMP_HW_IND_EQ:
		case XNET_OPCODE_CMP_B_IND_EQ:
		case XNET_OPCODE_CMP_W_IND_GT:
		case XNET_OPCODE_CMP_HW_IND_GT:
		case XNET_OPCODE_CMP_B_IND_GT:
		case XNET_OPCODE_CMP_W_IND_GE:
		case XNET_OPCODE_CMP_HW_IND_GE:
		case XNET_OPCODE_CMP_B_IND_GE:
		case XNET_OPCODE_ACCEPT_PACKET:
			return 2;
		case XNET_OPCODE_REJECT_PACKET:
		case XNET_OPCODE_LOADX_W :
		case XNET_OPCODE_LOADX_HW:
		case XNET_OPCODE_LOADX_B:
		case XNET_OPCODE_LOADX_IP_HDLEN:
		case XNET_OPCODE_LOADX_CONST:
		case XNET_OPCODE_LOADX_LEN:
			return 1;
		default:
			return OSI_UTIL_FAILURE;
	}
}


/*!
 *@brief
 *  osi_util_calcJumpLocations calculates the jump locations for the bpf filter 
 * the true and false  jump locatons.
 * Parameter    Type                 Direction    Description
 * BPFCode      sock_filter		Input     The Linux BPF Code for filtering 
 * xnetInstr    XNetInstruction         Output    The corresponding XNetInstruction 
 */
static char osi_util_calcJumpLocations( struct sock_filter *BPFCode, const XNetInstruction *xnetInstr)
{
	int counter;
	int8_t status=OSI_UTIL_SUCCESS;
	int jumptrue = BPFCode->jt,jumpfalse = BPFCode->jf;

	OSI_UTILITIES_ENTER();

	BPFCode->jt = BPFCode->jf = 0;

	/*Calucalute jumps for all the true case */
	for(counter=1;counter<=jumptrue;counter++)
	{
		OSI_UTILITIES_INFO(("\nOpcode:%d",xnetInstr[counter].operationCode));
		status = osi_util_opcodeGetNumJumps(xnetInstr[counter].operationCode);
		if(status == OSI_UTIL_FAILURE)
		{
			OSI_UTILITIES_EXIT(status);
		}
		BPFCode->jt = BPFCode->jt + status;
	}	

	/*Calucalute jumps for all the false case */
	for(counter=1;counter<=jumpfalse;counter++)
	{
		OSI_UTILITIES_INFO(("\nOpcode:%d",xnetInstr[counter].operationCode));
		status = osi_util_opcodeGetNumJumps(xnetInstr[counter].operationCode);
		if(status == OSI_UTIL_FAILURE)
		{
			OSI_UTILITIES_EXIT(status);
		}
		BPFCode->jf = BPFCode->jf + status;
	}
	OSI_UTILITIES_INFO(("\nXNetInstruction JumpTrue:%d, XNetInstruction Jumpfalse:%d,BPFCode->jt:%d,BPFCode->jt:%d",jumptrue,jumpfalse,BPFCode->jt,BPFCode->jf));

	OSI_UTILITIES_EXIT(status);
}


/*!
 *@brief
 *  osi_util_convertXNetFiltertoBPF converts XNet Filter paramters to Linux BPF filter. 
 * Parameter    Type                 Direction    Description
 * sockFilter   XNetFilterSettings	Input     The xnet parameters to filtering the  
 *                                                packets.
 * BPFilter	sock_fprog		Output    The Linux BPF filter paramters created 
 *                                                from sockFilter. 
 */
static char osi_util_convertXNetFiltertoBPF(const XNetFilterSettings *const sockFilter,struct sock_fprog *const BPFilter)
{

	uint32_t counter = 0;
	int8_t status = OSI_UTIL_SUCCESS;
	XNetInstruction *xnetInstr;
	struct sock_filter BPFCode;
	int noOfBPFs = 0; 	

	OSI_UTILITIES_ENTER();

	BPFilter->filter = NULL;
	BPFilter->len = 0;

	/*Loop through the list of Xnet filter and generate
	  the corresponding BPF filter*/
	while(counter < sockFilter->numInstructions)
	{
		xnetInstr = &sockFilter->instructions[counter];	
		switch(xnetInstr->operationCode)
		{
			case XNET_OPCODE_CMP_W_ABS_EQ:
				/* These command are the equivalent bpf commands for the above xnet instructions 
				   BPF_LD+BPF_W+BPF_ABS    A <- P[k:4]
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == k) ? jt : jf
				 */
				UTIL_BPF_STMT(BPFCode,(BPF_LD+BPF_W+BPF_ABS),xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue, xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_HW_ABS_EQ:

				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_ABS    A <- P[k:2]
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == k) ? jt : jf
				 */
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_B_ABS_EQ:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_ABS    A <- P[k:1]
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == k) ? jt : jf
				 */

				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_W_ABS_GT:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_ABS    A <- P[k:4]
				   BPF_JMP+BPF_JGT+BPF_K   pc += (A > k) ? jt : jf */ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGT+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_HW_ABS_GT:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_ABS    A <- P[k:2]
				   BPF_JMP+BPF_JGT+BPF_K   pc += (A > k) ? jt : jf */ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGT+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_B_ABS_GT:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_ABS    A <- P[k:1]
				   BPF_JMP+BPF_JGT+BPF_K   pc += (A > k) ? jt : jf */
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGT+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_W_ABS_GE:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_ABS    A <- P[k:4]
				   BPF_JMP+BPF_JGE+BPF_K   pc += (A >= k) ? jt : jf */
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGE+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_HW_ABS_GE:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_ABS    A <- P[k:2]
				   BPF_JMP+BPF_JGE+BPF_K   pc += (A >= k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGE+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_B_ABS_GE:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_ABS    A <- P[k:1]
				   BPF_JMP+BPF_JGE+BPF_K   pc += (A >= k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGE+BPF_K,  xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_MASK_W_ABS:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_ABS    A <- P[k:4]
				   BPF_ALU+BPF_AND+BPF_K   A <- A & k
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == 0) ? jf : jt */

				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_ALU+BPF_AND+BPF_K, xnetInstr->operand2);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				/* Compare the result to 0. IF non zero then jump the number of steps in true and if zero jump
				the number of steps in false */
				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, 0, xnetInstr->jumpFalse, xnetInstr->jumpTrue,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_MASK_HW_ABS:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_ABS    A <- P[k:2]
				   BPF_ALU+BPF_AND+BPF_K   A <- A & k
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == 0) ? jf : jt */

				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_ALU+BPF_AND+BPF_K, xnetInstr->operand2);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				/* Compare the result to 0. IF non zero then jump the number of steps in true and if zero jump
				the number of steps in false */
				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, 0, xnetInstr->jumpFalse, xnetInstr->jumpTrue,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_MASK_B_ABS:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_ABS    A <- P[k:1]
				   BPF_ALU+BPF_AND+BPF_K   A <- A & k
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == 0) ? jf : jt */

				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_ABS,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_ALU+BPF_AND+BPF_K, xnetInstr->operand2);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				/* Compare the result to 0. IF non zero then jump the number of steps in true and if zero jump
				the number of steps in false */
				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, 0, xnetInstr->jumpFalse, xnetInstr->jumpTrue,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_LOADX_W:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LDX+BPF_W+BPF_IMM   X <- k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LDX+BPF_W+BPF_IMM,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_LOADX_HW:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LDX+BPF_W+BPF_IMM   X <- k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LDX+BPF_W+BPF_IMM,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_LOADX_B:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LDX+BPF_W+BPF_IMM   X <- k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LDX+BPF_W+BPF_IMM,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_LOADX_IP_HDLEN:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   Need to check this ??
				   BPF_LDX+BPF_B+BPF_MSH   X <- 4*(P[k:1]&0xf)*/
				UTIL_BPF_STMT((BPFCode),BPF_LDX+BPF_B+BPF_MSH,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_LOADX_CONST:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LDX+BPF_W+BPF_IMM   X <- k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LDX+BPF_W+BPF_IMM,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_LOADX_LEN:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LDX+BPF_W+BPF_LEN   X <- len */
				UTIL_BPF_STMT((BPFCode),BPF_LDX+BPF_W+BPF_LEN,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_W_IND_EQ:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_IND    A <- P[X+k:4]
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				break;

			case XNET_OPCODE_CMP_HW_IND_EQ:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_IND    A <- P[X+k:2]
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_B_IND_EQ:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_IND    A <- P[X+k:1]
				   BPF_JMP+BPF_JEQ+BPF_K   pc += (A == k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_W_IND_GT:

				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_IND    A <- P[X+k:4]
				   BPF_JMP+BPF_JGT+BPF_K   pc += (A > k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGT+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_HW_IND_GT:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_IND    A <- P[X+k:2]
				   BPF_JMP+BPF_JGT+BPF_K   pc += (A > k) ? jt : jf  */ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGT+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_B_IND_GT:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_IND    A <- P[X+k:1]
				   BPF_JMP+BPF_JGT+BPF_K   pc += (A > k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGT+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_W_IND_GE:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_IND    A <- P[X+k:4]
				   BPF_JMP+BPF_JGE+BPF_K   pc += (A >= k) ? jt : jf */ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGE+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_CMP_HW_IND_GE:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_IND    A <- P[X+k:2]
				   BPF_JMP+BPF_JGE+BPF_K   pc += (A >= k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGE+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;
			case XNET_OPCODE_CMP_B_IND_GE:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_IND    A <- P[X+k:1]
				   BPF_JMP+BPF_JGE+BPF_K   pc += (A >= k) ? jt : jf*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JGE+BPF_K, xnetInstr->operand2, xnetInstr->jumpTrue,xnetInstr->jumpFalse,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_MASK_W_IND:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_IND    A <- P[X+k:4]
				   BPF_ALU+BPF_AND+BPF_K   A <- A & k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_ALU+BPF_AND+BPF_K, xnetInstr->operand2);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				/* Compare the result to 0. IF non zero then jump the number of steps in true and if zero jump
				the number of steps in false */
				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, 0, xnetInstr->jumpFalse, xnetInstr->jumpTrue,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_MASK_HW_IND:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_H+BPF_IND    A <- P[X+k:2]
				   BPF_ALU+BPF_AND+BPF_K   A <- A & k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_H+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_ALU+BPF_AND+BPF_K, xnetInstr->operand2);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				/* Compare the result to 0. IF non zero then jump the number of steps in true and if zero jump
				the number of steps in false */
				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, 0, xnetInstr->jumpFalse, xnetInstr->jumpTrue,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_MASK_B_IND:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_B+BPF_IND    A <- P[X+k:1]
				   BPF_ALU+BPF_AND+BPF_K   A <- A & k*/ 
				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_B+BPF_IND,xnetInstr->operand1);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_ALU+BPF_AND+BPF_K, xnetInstr->operand2);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				/* Compare the result to 0. IF non zero then jump the number of steps in true and if zero jump
				the number of steps in false */
				UTIL_BPF_JUMP((BPFCode),BPF_JMP+BPF_JEQ+BPF_K, 0, xnetInstr->jumpFalse, xnetInstr->jumpTrue,xnetInstr);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			case XNET_OPCODE_ACCEPT_PACKET:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_LD+BPF_W+BPF_LEN    A <- len
				   BPF_RET+BPF_A*/

				UTIL_BPF_STMT((BPFCode),BPF_LD+BPF_W+BPF_LEN,0);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				UTIL_BPF_STMT((BPFCode),BPF_RET+BPF_A,0);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);

				break;

			case XNET_OPCODE_REJECT_PACKET:
				/* These command are the equivalent bpf commands for the above xnet instruction. 
				   BPF_RET+BPF_K */
				UTIL_BPF_STMT((BPFCode),BPF_RET+BPF_K, 0);
				ADD_BPF_CODE_TO_FILTER(BPFCode,BPFilter,noOfBPFs);
				break;

			default:
				OSI_UTILITIES_ERROR(("Invalid OP-CODE. xnetInstr->operationCode = %d \n",xnetInstr->operationCode));
				status = OSI_UTIL_FAILURE;	
				OSI_UTILITIES_EXIT(status);/*goto U_EXIT;*/
				break; /* Dummy break for klocwork misra*/
		}
		counter++;
		if(status == OSI_UTIL_FAILURE) {
			break;
		}
	}


	if(status == OSI_UTIL_SUCCESS)
	{
		OSI_UTILITIES_INFO(("\n Converted Succussfully to Linux type"));
		BPFilter->len  = noOfBPFs;
#ifdef _STORAGE_UTILITIES_DEBUG
		printf("\nPrinting BPF Filter Parameters in HEX");
		printf("\n{code,  jt, jf, k},");
		for(counter=0;counter<noOfBPFs;counter++)	
		{
			printf("\n{%x, %x, %x, %x},",BPFilter->filter[counter].code,BPFilter->filter[counter].jt,BPFilter->filter[counter].jf,BPFilter->filter[counter].k);	

		}
		printf("\n");
#endif
	}
	else
	{
		OSI_UTILITIES_INFO(("\nConversion to BPF failed"));
		if(BPFilter->filter)
		{
			/*Freeing Memory allocated for filter*/
			free(BPFilter->filter);
			BPFilter->filter = NULL;

		}
	}


	OSI_UTILITIES_EXIT(status);
}


static int osi_util_bindRawSocketToInterface(const char *const ifName, int rawsock, int protocol)
{

        struct sockaddr_ll sll;
        struct ifreq ifr;

        bzero(&sll, sizeof(sll));
        bzero(&ifr, sizeof(ifr));

	memset(ifr.ifr_name,'\0',IFNAMSIZ);

	/* First Get the Interface Index  */
	if(strlen(ifName) >= IFNAMSIZ)
	{
	        strncpy((char *)ifr.ifr_name, ifName, IFNAMSIZ-1);
		ifr.ifr_name[IFNAMSIZ-1] = '\0';
	}
	else
	{
	        strncpy((char *)ifr.ifr_name, ifName, strlen(ifName));
	}

        if((ioctl(rawsock, SIOCGIFINDEX, &ifr)) == -1)
        {
                OSI_UTILITIES_ERROR(("Error getting Interface index. errno = %d \n",errno));
                return OSI_UTIL_FAILURE; 
        }

        /* Bind our raw socket to this interface */
        sll.sll_family = AF_PACKET;
        sll.sll_ifindex = ifr.ifr_ifindex;
        sll.sll_protocol = htons(protocol);

        if((bind(rawsock, (struct sockaddr *)&sll, sizeof(sll)))== -1)
        {
                OSI_UTILITIES_ERROR(("Error binding raw socket to interface. errno= %d\n",errno));
                return OSI_UTIL_FAILURE;
        }

        return OSI_UTIL_SUCCESS;
}



/********************************************************************************/
/*** P U B L I C  I N T E R F A C E ****************************************/
/********************************************************************************/


/*!
 *@brief
 *  xnet_create_raw_socket creates a raw network socket that bypasses the TCP/IP stack.
 * Prerequisites: The API library has been initialised.
 * Parameter    Type                 Direction    Description
 * ifName       XNetIfName           Input        The name of the interface associated with the
 *                                                raw socket.
 * flags        uint32_t             Input        The POSIX flags to be applied to the socket.
 *                                                This value shall be zero or O_NONBLOCK.
 * socketFilter XNetFilterSettings*  Input        A pointer to the filter parameters to be
 *                                                applied to incoming packets on this socket.
 */
int xnet_create_raw_socket(
		const XNetIfName ifName,
		const uint32_t flags,
		const XNetFilterSettings *const sockFilter)
{

	int rawSocket=-1;
	struct sock_fprog BPFilter={0};
	int fdflags;
	uint32_t temp_fdflags = 0;
	struct sock_filter rjtPktFilter = BPF_REJECT_ALL_PACKETS; 
	struct sock_fprog  rjtPktFprog = { 1, &rjtPktFilter};
	char readbuff[50];
	int success = -1;

do {
		OSI_UTILITIES_ENTER();

		display_baseline_version();
		
	#ifdef _STORAGE_UTILITIES_DEBUG
		if(sockFilter == NULL)
		{
			OSI_UTILITIES_ERROR(("sockFilter is NULL"));
			OSI_UTILITIES_EXIT(rawSocket);
		}
	#endif

		/* Create a socket with SOCK_RAW type and domain set to PF_PACKET */
		if ((rawSocket=socket(PF_PACKET, SOCK_RAW, htons(ETH_P_ALL)))<0) 
		{
			OSI_UTILITIES_ERROR(("Could not create Socket. errno = %d \n",errno));			   
			break;
		}

		if(osi_util_bindRawSocketToInterface(ifName, rawSocket, ETH_P_ALL)<0)
		{
				 OSI_UTILITIES_ERROR(("BindRawSocketToInterface"));				 
				 break;				 
		}

		/*On setting the filter, packets which are already queued up on the socket
		  are not discarded. To fix this, we set the bpf to reject all packets and
		  read all the packets which are already queued on the socket. In this 
		  way no queued up packets are availble to be read by client*/

		if (setsockopt(rawSocket, SOL_SOCKET, SO_ATTACH_FILTER,&rjtPktFprog, sizeof(rjtPktFprog)) == 0) 
		{
			/*
			 * Here we set the socket to O_NONBLOCK so that we can
			 * can read all the data that is already queued.
			 * After all data has been read, we restore the flag back. 
			 */
			if ((fdflags = fcntl(rawSocket, F_GETFL, 0)) != -1)
			{
				if (fcntl(rawSocket, F_SETFL, (uint32_t) fdflags | (uint32_t) O_NONBLOCK) >= 0) 
				{
					/*Read all data here */
					while (recv(rawSocket, readbuff, sizeof(readbuff),MSG_TRUNC) >= 0) {
						;
					}

					/*The O_NONBLOCK can fail with EAGAIN error message. If there is any other
					error message break*/
					if( errno != EAGAIN)
					{
						OSI_UTILITIES_ERROR((" recv failed when clearning all queued up packets. errno = %d \n",errno)); 						
						break;
					}

					if(fcntl(rawSocket, F_SETFL, fdflags) == -1)
					{
						OSI_UTILITIES_ERROR((" Could not restore the flags for the socket. errno = %d",errno));						
						break;
					}
				}
				else
				{
					OSI_UTILITIES_ERROR(("fcntl failed for F_SETFL. errno = %d",errno));					
					break;
				}
			}
			else
			{
				OSI_UTILITIES_ERROR(("fcntl failed for F_GETFL. errno = %d",errno));				
				break;
			}
		}
		else
		{
			OSI_UTILITIES_ERROR(("SO_ATTACH_FILTER to attach the packet filter failed. errno = %d",errno));			
			break;
		}

		/*If the flag is O_NONBLOCK then set it or else ignore*/
		fdflags = fcntl(rawSocket,F_GETFL,0);
		if(fdflags == -1)
		{
			OSI_UTILITIES_ERROR(("fcntl failed for F_GETFL. errno = %d \n",errno));		
			break;
		}		
		
		if(flags & (uint32_t) O_NONBLOCK)
		{
			 temp_fdflags = (uint32_t) fdflags;
			 temp_fdflags |= (uint32_t) O_NONBLOCK;
			 fdflags = temp_fdflags;
		}
		else
		{
			 temp_fdflags = (uint32_t) fdflags;
			 temp_fdflags &= (uint32_t) (~((uint32_t) O_NONBLOCK));
			 fdflags = temp_fdflags;
		}

		if(fcntl(rawSocket,F_SETFL,fdflags) == -1 )
		{
			OSI_UTILITIES_ERROR(("fcntl to set the fd. errno = %d \n",errno));			
			break;
		}

		/*Convert the format specified in XNetFilter to Linux BPF filter. */
		if(osi_util_convertXNetFiltertoBPF(sockFilter,&BPFilter) < 0)
		{
			OSI_UTILITIES_ERROR(("Conversion from Xnet filter to BPF failed"));		
			
			break;
		}

		/* Attach the filter to the socket */
		if(setsockopt(rawSocket, SOL_SOCKET, SO_ATTACH_FILTER,
					&BPFilter, sizeof(BPFilter))<0)
		{
			OSI_UTILITIES_ERROR(("setsockopt SO_ATTACH_FILTER failed. errno = %d \n",errno));			
			break;
		}
		success = 1;
	}while(0);

	if(rawSocket >= 0 && success != 1)
	{
		close(rawSocket);
		rawSocket = -1;
	}

	/*Free the BPF filter*/
	if(BPFilter.filter) {
		free(BPFilter.filter);
	}

	return rawSocket;
}

/*!
 *@brief
 *  xnet_close_raw_socket closes a raw socket and release any resources.
 * Prerequisites : The API library has been initialised. The socket has previously been created
 * by a call to xnet_create_raw_socket.
 * Parameter    Type                  Direction   Description
 * sock       int                   Input       The raw socket to be closed.
 */
void xnet_close_raw_socket(const int sock)
{
	close(sock);
}

