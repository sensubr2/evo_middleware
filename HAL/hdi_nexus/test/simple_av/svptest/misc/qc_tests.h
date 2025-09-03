/* This module is used for executing test functions on the STB */
#ifndef QC_TESTS_H
#define QC_TESTS_H

/* #define NULL 0 */
#include "nskldi.h"

#ifndef H_NSKLDI
#define NSK_INFO_REGS void
#endif

typedef void COMMAND_FUNC(unsigned long instance, unsigned short status, NSK_INFO_REGS *info_out) ;
typedef void INTERRUPT_FUNC(unsigned long instance, unsigned long async_reason);

#ifdef __cplusplus
extern "C" 
{
#endif

void QC_RegInterruptFunc(COMMAND_FUNC* cfunc, INTERRUPT_FUNC* ifunc);
unsigned short Wrapper_ExecuteCmd (unsigned long instance, NSK_CMD_BLOCK *nsk_cmd);

unsigned int QC_ExeCmd(	unsigned int command, 
						unsigned int * data_length /* RPC IN OUT */, 
						unsigned char * data /* RPC IN OUT SIZEPARAM(data_length) */, 
						unsigned int * general_val /* RPC IN OUT */,
						char * null_term_data /* RPC IN OUT SIZENULL SIZECONST(256)*/
						);

#ifdef __cplusplus
}
#endif

enum{
	PING,
    FLUSH_TEST_2,
	FLUSH_TEST_3,
	PREEMPT_TEST_2,
	PREEMPT_TEST_3,
	INTERRUPTS_TEST,
	ICAM_INTERRUPT_TEST,
	INIT_FILE_SYSTEM
};

/* flush defenitions */
#define FLUSH_TASK_STACK_SIZE	0x10
#define FLUSH_TASK_QUEUE_SIZE	0x10

/* Definition of Warning and Status register size in unsigned longs */
#define SVPINFO_ERROR_SIZE      2
#define SVPINFO_WARNING_SIZE    1
#define SVPINFO_CTRL_SIZE       1

/* Structure of the info data returned in a status */
typedef struct _SVP_INFO
{
 unsigned long  err[SVPINFO_ERROR_SIZE];
 unsigned long  warning[SVPINFO_WARNING_SIZE];
 unsigned long  ctrl_out[SVPINFO_CTRL_SIZE];
} SVP_INFO;

#endif
