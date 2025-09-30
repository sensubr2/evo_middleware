/*
  THIS FILE HAS BEEN MODIFIED OR ADDED BY STMicroelectronics, Inc. 1999-2003
*/

/**
*** (c) Copyright Hewlett-Packard Company 1999-2003
*** 
*** This program is free software; you can redistribute it and/or
*** modify it under the terms of the GNU General Public License
*** as published by the Free Software Foundation; either version
*** 2 of the License, or (at your option) any later version.
***
*** This program is distributed in the hope that it will be useful,
*** but WITHOUT ANY WARRANTY; without even the implied warranty of
*** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
*** General Public License for more details.
*** 
*** You should have received a copy of the GNU General Public License
*** along with this program; if not, write to the Free Software
*** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**/

/* 
** st200_syscalls.h - definitions for verilog simulation of system calls
** and emulation of system calls.
** This include file may be included by either C or assembly code.
*/

/*
** static char sccs_id[] = "@(#)st200_syscalls.h	1.4 07/13/00 09:29:43";
*/

#ifndef INCLUDED_ST200_SYSCALLS_H
#define INCLUDED_ST200_SYSCALLS_H

/* These definitions used to be here, so include it for the sake of
   our users. */
#include <machine/reg_usage.h>

/* We used to simulate operating system calls by checking that the PC was
   a special value, but we now model that by using a special device
   for the simulated OS. A store of any value into a register in that
   device causes a simulated operating system call.
*/

/* --------------- System call numbers --------------------------- */
#define SC_probe		0 /* A nop syscall for testing purposes */
#define SC_exit			1
#define SC__exit		1
/* #define SC_outbyte		2 */
/* #define SC_inbyte		3 */
#define SC_close  		4
#define SC__close  		4
/* #define SC_fork  		5 */
#define SC_fstat  		6
#define SC__fstat  		6
#define SC_link  		7
#define SC__link  		7
#define SC_unlink  		8
#define SC__unlink  		8
#define SC_lseek  		9
#define SC__lseek  		9
#define SC_open  		10
#define SC__open  		10
#define SC_read  		11
#define SC__read  		11
#define SC_getpid  		12
#define SC__getpid  		12
#define SC_kill  		13
#define SC__kill  		13
#define SC_stat  		14
#define SC__stat  		14
#define SC_times  		15
#define SC__times  		15
#define SC_gettimeofday  	16
#define SC__gettimeofday  	16
#define SC_write  		17
#define SC__write  		17
#define SC_chmod  		18
#define SC__chmod  		18
#define SC_isatty		19
#define SC_sbrk                 20
#define SC__sbrk                20

/* The following system calls are experimentally defined using
   a syscall (illegal) instruction, and implemented in crt0.c.
   This mechanism passes the system call number in r15 rather
   than r63.
*/

#define SC_sigreturn		21
#define SC_sigprocmask          22
#define SC_sigpending           23
#define SC_sigaction            24
#define SC_raise                25
#define SC_getitimer            26
#define SC_setitimer            27


/* the following syscall use the normal syscall mechanism */

#define SC_dup                  28
#define SC_dup2                 29
#define SC_netdev               30
#define SC__netdev_io           30

/* the following syscalls are included in the OS20 library */

#define SC_semaphore_signal                31
#define SC_semaphore_wait_fifo             32
#define SC_semaphore_wait_fifo_timeout     33
#define SC_semaphore_wait_priority         34
#define SC_semaphore_wait_priority_timeout 35
#define SC_task_delay_until                36
#define SC_task_deschedule                 37
#define SC_task_reschedule                 38
#define SC_task_schedule                   39
#define SC_reset_timer                     40
#define SC_start_timers                    41
#define SC_interrupt_unlock                42
#define SC_interrupt_lock                  43

/* implemented both in OS20 and Lx now     */

#define SC_interrupt_raise                 44
#define SC_interrupt_disable               45
#define SC_interrupt_enable                46
#define SC_interrupt_clear                 47


/* even more syscalls (normal syscall mechanism) */

#define SC_fcntl			   48
#define SC__fcntl			   48
#define SC_getdirentries		   49
#define SC_mkdir		   	   50
#define SC_rmdir		           51
#define SC_access		           52
/* #define SC_chmod		           53 already defined. */
#define SC_chdir		           54
#define SC_sleep		           55
#define SC__sleep		           55

/* Following is implemented in crt0 */
#define SC_set_psw		           56
#define SC_get_psw		           66

#define SC_interrupt_install		   57
#define SC_interrupt_uninstall		   58
#define SC_dpu_enable                      59
#define SC_dpu_get_region                  60
#define SC_dpu_set_region                  61
#define SC_ipu_enable                      62
#define SC_ipu_get_region                  63
#define SC_ipu_set_region                  64

/* sysconf syscall (normal syscall)	*/
#define SC_sysconf			   65

/* dirent support */
#define SC_getdents			   66

#endif /* ndef INCLUDED_ST200_SYSCALLS_H */
