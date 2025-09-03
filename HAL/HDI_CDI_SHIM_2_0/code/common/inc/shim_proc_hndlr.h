/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  SHIM proc debug
*  File Name           :  proc_hndlr.h
*  Author              :  Babu Shanmugam
*
*  Description         :  Definitions macros used in common
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef SHIM_PROC_REG_HNDLR_H
#define SHIM_PROC_REG_HNDLR_H

#define MAX_PROC_NAME_LEN   32
#define MAX_PROC_DATA	    (4096)
#define DEFAULT_PROC_BUFFER    (1024)

#define CMD_LIST_ALL        "listall"
#define PROC_MALLOC         malloc
#define FIFO_IN_PATH        "/fifo/proc_in"
#define FIFO_OUT_PATH       "/fifo/proc_out"

typedef void  (READ_HNDLR)(char *,unsigned int, char *);

typedef struct _proc_reg {
	char comp_name[MAX_PROC_NAME_LEN];
	READ_HNDLR *read_hndlr;
    unsigned int req_buf_size;  
}PROC_REGISTRY;

int proc_register_hndlr(PROC_REGISTRY *reg);
#endif /* SHIM_PROC_REG_HNDLR_H */



