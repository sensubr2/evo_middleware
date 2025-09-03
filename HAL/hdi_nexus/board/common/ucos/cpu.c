/*
 * File: cpu.c
 *
 * MIPS-specific stuff for the uC/OS Real-time multitasking kernel
 *
 * Created by Jean J. Labrosse. 
 * MIPS port by Phil Bunce (pjb@carmel.com) based on the ARM port 
 * by Marco Graziano (marcog@crl.com).
 *
 */
/***************************************************************************
*     (c)2004-2009 Broadcom Corporation
*
*  This program is the proprietary software of Broadcom Corporation and/or its licensors,
*  and may only be used, duplicated, modified or distributed pursuant to the terms and
*  conditions of a separate, written license agreement executed between you and Broadcom
*  (an "Authorized License").  Except as set forth in an Authorized License, Broadcom grants
*  no license (express or implied), right to use, or waiver of any kind with respect to the
*  Software, and Broadcom expressly reserves all rights in and to the Software and all
*  intellectual property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU
*  HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY
*  NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1.     This program, including its structure, sequence and organization, constitutes the valuable trade
*  secrets of Broadcom, and you shall use all reasonable efforts to protect the confidentiality thereof,
*  and to use this information only in connection with your use of Broadcom integrated circuit products.
*
*  2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH RESPECT TO
*  THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL IMPLIED WARRANTIES
*  OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE,
*  LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION
*  OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF
*  USE OR PERFORMANCE OF THE SOFTWARE.
*
*  3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR ITS
*  LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL, INDIRECT, OR
*  EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY RELATING TO YOUR
*  USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM HAS BEEN ADVISED OF
*  THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT
*  ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE
*  LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF
*  ANY LIMITED REMEDY.
*
* $brcm_Workfile: cpu.c $
* $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2 $
* $brcm_Date: 9/8/11 11:19p $
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/board/common/ucos/cpu.c $
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/2   9/8/11 11:19p ksk
* CSP454145: Back to previous version.
* 
* 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   9/8/11 3:45p ksk
* CSP454145: Moving to issue21
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   11/6/09 2:30p cnovak
* CSP269600: Add some chip registers to the exception report.
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   3/13/09 2:24p cnovak
* CSP214661: Make work-around more generic.
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   3/2/09 5:26p cnovak
* CSP207141: Add header. Add temp work-around for crash issue.
* 
***************************************************************************/

#include <stdio.h>

#include "ucos.h"
#include "ucos710a.h"

#include "hditype.h"
#include "hdikernl.h"

#include "type.h"
#include "bstd.h"
#include "reset.h"
#include "diagout.h"

/* In the ucos implementation. No header */
extern void IRQEnable(int);

#define MAXINTHNDLRS 8

typedef void (*PFV)(void);
typedef void (*PTV)(void *);

static PFV IRQVector[MAXINTHNDLRS];
static PFV SoftwareTrap[SW_TRAP_7+1];

static BOOLEAN g_StopOnException = TRUE;

/****************************************************************************
    Prototypes that don't exist in a header file -- yet...
****************************************************************************/
extern ULONG GetEPC(void);
extern ULONG GetErrEPC(void);
extern ULONG GetBadVAddr(void);
extern ULONG GetContext(void);
extern ULONG GetTLBL(void);
extern ULONG GetTLBH(void);

void DiagOutException(void) { }
             
/****************************************************************************
    Static function prototypes 
****************************************************************************/
static void CPU_P_DumpCpuRegs(ULONG * regs, int numRegs);
static void CPU_P_DumpCrashLog(ULONG exc_code, ULONG exc_cause, ULONG exc_sr, ULONG * regs);
static void CPU_P_PrintTimeStamp(void);

/****************************************************************************
    Interrupt service routine dispatcher
****************************************************************************/
int
DispatchIRQ(ULONG exc_cause, ULONG exc_sr, UBYTE which, ULONG *regsave)
{
    extern  UBYTE OSIntNesting; /* defined in os.c */
    ULONG   Mask = SR_IBIT8;
    ULONG   Status;
    UBYTE   exc_code;
    int IRQNum = 7;
    int taskSwitchRequired = 0;
   
    Status = 0;
    /* increment nesting counter */
    OSIntNesting++;

    Status = exc_cause & exc_sr & SR_IMASK;
    exc_code = (exc_cause & 0x7c)>>2;

#if (BCHP_CHIP == 7325)
    if (exc_code == 0) {
        ULONG ra = regsave[T_RA];
        ULONG epc = regsave[T_ADDR];
        /* Looking for a corrupted EPC[31:28] when an interrupt occurs during j/jal.
           EPC[31:28] should equal RA[31:28].
        */
        if ((epc & 0xF0000000) != (ra & 0xF0000000)) {
            #if 0
                printf("EPC: 0x%08lx Cause: %08lx Status: %08lx RA: %08lx ", epc, exc_cause, exc_sr, ra);
                CPU_P_PrintTimeStamp();
            #endif
            epc &= 0x0FFFFFFF;
            epc |= (ra & 0xF0000000);
            regsave[T_ADDR] = epc;
        }
    }
#endif

    switch (exc_code){
    case 0: /* Interrupt */
        while (IRQNum >= 0) {
            if (Status & Mask) {
                if (IRQVector[IRQNum]) {
                    (*(IRQVector[IRQNum]))();
                } else {
                    ; /* spurious interrupt */
                }
                break;
            }
            Mask = Mask >> 1;
            IRQNum--;
        }
        taskSwitchRequired = 1;
        break;
    case 8: /* Syscall */
        if (SoftwareTrap[which] != NULL){
            (*(SoftwareTrap[which]))();
        }
        taskSwitchRequired = 0;
        break;
    default:
        /* Everything else is handled as a crash exception */
        CPU_P_DumpCrashLog(exc_code, exc_cause, exc_sr, regsave);
        if (g_StopOnException) {
            while(1);
        }
        break;
    }
    
    /* call exit routine - return TRUE if a context switch is needed */
    return taskSwitchRequired; 
}
 

/***********************************************************************
*  PFV IRQInstall(int IRQNum, PFV ISRFun)
*
* Install and enable a new Interrupt Service Routine.
*
* int IRQNum - interrupt request number
* PFV ISRFun - new interrupt handler
*
* Return:
*     The old interrupt service routine address.
*/
PFV
IRQInstall(int IRQNum, PFV ISRFun)
{
        PFV OldISR;
 
        /* Sanity check */
        if (IRQNum < 0 || IRQNum >= MAXINTHNDLRS)
                return((PFV)0);
 
        /* Get old ISR function */
        OldISR = IRQVector[IRQNum];
 
        /* Replace with new ISR function */
        IRQVector[IRQNum] = ISRFun;
 
        /* Enable the interrupt */
        IRQEnable(IRQNum);
 
        return(OldISR);
} /* IRQInstall */

/***********************************************************************
*  ULONG *BuildNewStack(ULONG *stk,PTV task,void *pdata)
*/
ULONG *BuildNewStack(ULONG *stk,PTV task,void *pdata)
{
    stk -= E_SIZE;
    stk[E_RA] = (ULONG)task;
    stk[E_A0] = (ULONG)pdata;
    stk[E_EPC] = (ULONG)task;
    return(stk);
}

/***********************************************************************
*  void wrdiagc(char c)
*  void wrdiags(char *p)
*   Diagnostic functions. These write chars or strings into a
*   specific place in memory. Turn DIAG_ON in ucos.h if you
*   want to use them.
*/
#ifdef DIAG_ON
void wrdiagc(int c)
{
    static char *diagptr = (char *)0x80060000;

    *diagptr++ = c;
}

void wrdiags(char *p)
{
    for (;*p;p++) wrdiagc(*p);
    wrdiagc(' ');
}
#endif

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetSoftwareTrap(TRAP_NUMBERS number, void (*trap_routine) (void))
{
 
        /* Sanity check */
    if (number < 0 || number > SW_TRAP_7){
        return PARAMETER_ERROR;
    }
 
    /* Replace with new ISR function */
    SoftwareTrap[number] = trap_routine;
 
    return OK;
} 

/****************************************************************************
****************************************************************************/
void 
HDIInitVectorTable(void)
{
    int i;

    for (i=0; i<=SW_TRAP_7; i++) {
        SoftwareTrap[i] = NULL;
    }
}

/****************************************************************************
****************************************************************************/
static void
CPU_P_PrintTimeStamp(void)
{
    ULONG currentTicks;
    int hours, minutes, seconds;
    int milliseconds;
    
    currentTicks = OSTimeGet();

    /* 1 tick every 10 ms */
    milliseconds = currentTicks * 10;
    
    /* Calculate the time   */
    hours = (milliseconds)/3600000;
    milliseconds = milliseconds % 3600000;
    minutes = (((milliseconds)/60000))%60000;
    milliseconds = milliseconds % 60000;
    seconds = (milliseconds/1000)%1000;
    milliseconds = milliseconds % 1000;

    printf("SysTime: %02u:%02u:%02u.%03u\n", hours, minutes, seconds, milliseconds);
}

/****************************************************************************
****************************************************************************/
static void 
CPU_P_DumpStack(ULONG * regs)
{
    int i;
    ULONG * sp;
    
    sp = (ULONG *)regs[T_SPARE]; 

    printf("stack @ %p\n   ", (void *)sp);
    
    /* Try to make sure stack is at a valid address so we don't hang 
       taking another look-up exception
    */
    {
        unsigned int a;
        a = ((*sp) & 0xF0000000) >> 28;
        if ((a != 0xa) && (a != 0x8)) {
            return;
        }
    }
    
    for (i = 0; i < 32; i++) {
        printf("%08lx ", *sp);
        sp++;
        if ((i+1)%8 == 0) {
            printf("\n   ");
        }
    }
    if ((i+1)%8) {
        printf("\n");
    }
}

/****************************************************************************
****************************************************************************/
#include "bchp_sun_gisb_arb.h"
#include "priv/nexus_core.h"
static void 
CPU_P_DumpChipRegs(void)
{
    uint32_t reg;
    BREG_Handle hReg = g_NEXUS_pCoreHandles->reg;

    /* In case we're not building a target chip */
    BSTD_UNUSED(reg);
    BSTD_UNUSED(hReg);

#if (BCHP_CHIP == 7325)
    reg = BREG_Read32(hReg, BCHP_SUN_GISB_ARB_ERR_CAP_ADDR);
    printf("ADDR: %08x ", reg);
    reg = BREG_Read32(hReg, BCHP_SUN_GISB_ARB_ERR_CAP_STATUS);
    printf("STATUS: %08x ", reg);
    reg = BREG_Read32(hReg, BCHP_SUN_GISB_ARB_ERR_CAP_MASTER);
    printf("MASTER: %08x\n", reg);
    printf("\n");
#endif
}

/****************************************************************************
****************************************************************************/
static const char * registerName[] = {
    "AT", 
    "V0", "V1", 
    "A0", "A1", "A2", "A3", 
    "T0", "T1", "T2", "T3", "T4", "T5", "T6", "T7", 
    "S0", "S1", "S2", "S3", "S4", "S5", "S6", "S7", 
    "T8", "T9", 
    "S8", 
    "RA", 
    "HI", "LO", 
    "SR", 
    "SP", "AD"
}; 

static void 
CPU_P_DumpCpuRegs(ULONG * regs, int numRegs)
{
    int i;
    
    for (i = 0; i < numRegs; i++) {
        //printf("%2d: 0x%.8lx\n", i, pulRegs[i]);
        printf("%s: 0x%.8lx  ", registerName[i], regs[i]);
        if (((i+1)%4) == 0) {
            printf("\n");
        }
    }
    if ((i+1)%4) {
        printf("\n");
    }
}

/****************************************************************************
****************************************************************************/
static const char * exceptionName[] = {
/*0*/   "Int (Interrupt)", 
        "Mod (TLB modification)",
        "TLBL (TlbRefill - load or inst fetch)",
        "TLBS (TlbRefill - store)",
        "AdEL (AddrError - load or inst fetch)",
/*5*/   "AdES (AddrError - store)",
        "IBE (BusError - instruction)",
        "DBE (BusError - data)",
        "Sys (Syscall)",
        "Bp (Breakpoint)",
/*10*/  "RI (Reserved Instruction)",
        "CpU (Coprocessor Unusable)",
        "Ov (Integer Overflow)",
        "Tr (Trap)",
        "VCEI (Virtual coherency inst)",
/*15*/  "FPE (Floating point)",
        /* 16-22 Reserved */
        "Unk", "Unk", "Unk", "Unk", "Unk", "Unk", "Unk", 
/*23*/  "WATCH", 
        "MCheck (Machine Check)", 
        /* 25-30 Reserved */
        "Unk", "Unk", "Unk", "Unk", "Unk", "Unk", 
/*31*/  "VCED (Virtual coherency data)", 
}; 

static void
CPU_P_DumpCrashLog(ULONG exc_code, ULONG exc_cause, ULONG exc_sr, ULONG * regs)
{
    ULONG epc;
    UBYTE taskId;
    
    /* Flush any queued debug messages */
    DiagOutException();

    /* Clear the status register. Not exactly sure why we're doing this... */
    SetSR(0);

    /* Grab register values common to all exceptions */
    if (exc_code == 2) {
        epc = regs[T_ADDR];
    } else {
        epc = GetEPC();
    }
    taskId = OSGetTaskID();

    printf("\n\n");
    
    /* Dump the exception name */
    if (exc_code < sizeof(exceptionName)) {
        printf("Exception %ld: %s\n", exc_code, exceptionName[exc_code]);
    } else {
        printf("Exception %ld\n", exc_code);
    }

    /* Dump the system time of the crash */
    CPU_P_PrintTimeStamp();

    /* Dump for all exceptions */
    printf("EPC    : 0x%08lx\n", epc);
    printf("Cause  : 0x%08lx\n", exc_cause);
    printf("Status : 0x%08lx\n", exc_sr);
    printf("Task   : %d\n", taskId);
    
    /* badvaddr for address exceptions */
    if ((exc_code >= 1) && (exc_code <= 5)) {
        ULONG badvaddr = GetBadVAddr();
        printf("BadVA  : 0x%08lx\n", badvaddr);
    }
    /* TLB information for TLB exceptions */
    if ((exc_code >= 1) && (exc_code <= 3)) {
        ULONG context = GetContext();
        ULONG tlbl = GetTLBL();
        ULONG tlbh = GetTLBH();
        printf("Context: 0x%08lx\n", context);
        printf("Lo     : 0x%08lx\n", tlbl);
        printf("Hi     : 0x%08lx\n", tlbh);
    } 
    /* ErrEPC for CpU/VCEI/VCED */
    if ((exc_code == 11) || (exc_code == 14) || (exc_code == 31)) {
        ULONG errepc = GetErrEPC();
        printf("ErrEPC : 0x%08lx\n", errepc);
    }

    CPU_P_DumpCpuRegs(regs, T_SIZE);
    CPU_P_DumpChipRegs();
    CPU_P_DumpStack(regs);
}

