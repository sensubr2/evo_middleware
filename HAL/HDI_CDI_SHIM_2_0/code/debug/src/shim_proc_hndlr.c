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
 *  File Name           :  proc_hndlr.c
 *  Author              :  Babu Shanmugam
 *
 *  Description         :  SHIM proc handler functions
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
/*CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive01276072 - Interface shall be provided in SHIM so that graphics component shall monitor the debug configuration file v2.88 */
/*CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230 */

#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "type.h"
#include "ucos.h"
#include "hditype.h"
#include "hdicore.h" 
#include "shim_proc_hndlr.h"

#ifndef STBS

int _printf(char *f, ...);

#define proc_dbg    _printf
#define DELIMITER "#"
#define MAX_OUTPUT_BUFFER (25*1024)

int _printf(char *f, ...){
   return 0;
}
 

int proc_in_r_fd, proc_out_w_fd;

typedef struct _proc_reg_list{
   PROC_REGISTRY entry;
   struct _proc_reg_list *next, *prev;
}PROC_REG_LIST;

PROC_REG_LIST *proc_list_head = NULL;
static int num_components = 0;

#define FIND_LAST_ENTRY(res)        \
{                             \
   res = proc_list_head;            \
   while(res && res->next){         \
      res = res->next;           \
   }                          \
}

#define FIND_ENTRY(res, name)                         \
{                                            \
   res = proc_list_head;                           \
   while(res && strncmp(name, res->entry.comp_name,strlen(res->entry.comp_name))){    \
      res = res->next;                          \
   }                                         \
}
int CreateAndOpenReadWriteFifo(void);
void proc_unregister_hndlr(char *comp_name);
void proc_input_fn(void);
void DebugMonitorTask(void *d);
extern void UpdateDebugConfigStatus(void);
extern void Update_RegisteredDebugConfigStatus(void);
int proc_register_hndlr(PROC_REGISTRY *reg){
   PROC_REG_LIST *last = NULL, *new = NULL;

   FIND_LAST_ENTRY(last);
   if (reg->req_buf_size > MAX_OUTPUT_BUFFER)
   {
      proc_dbg("Component is requesting more memory than what is allowed: MaxAllowed: %d, requested size: %d\n",MAX_OUTPUT_BUFFER,reg->req_buf_size);
      return -1;
   }

   new = (PROC_REG_LIST *)PROC_MALLOC(sizeof(PROC_REG_LIST));
   if(!new){
      proc_dbg("memory allocation for the new entry failed\n");
      return -1;
   }
   if(!last){
      proc_list_head = new;
   }else{
      last->next = new;
   }
   new->prev = last;
   new->next = NULL;
   new->entry.read_hndlr = reg->read_hndlr;
   strcpy(new->entry.comp_name, reg->comp_name);
   new->entry.req_buf_size = reg->req_buf_size;
   num_components++;

   return 0;
}

void proc_unregister_hndlr(char *comp_name){
   PROC_REG_LIST *item = NULL, *prev, *next;;

   FIND_ENTRY(item, comp_name);
   if(!item){
      proc_dbg("entry for %s, is not found\n", comp_name);
      return;
   }

   prev = item->prev;
   next = item->next;

   if(prev)
      prev->next = next;
   else{
      proc_list_head = next;
   }

   if(next)
      next->prev = prev;

   num_components--;
   return;
}

void proc_input_fn(void){
    struct pollfd fds[1] = {{
      .fd = proc_in_r_fd,
         .events = POLLIN,
         .revents = 0
    }};
    int rv = 0;
    char buf[MAX_PROC_NAME_LEN];
    char component[MAX_PROC_NAME_LEN];
    char *argument_list=NULL;
    int component_length;
    PROC_REG_LIST *item = NULL;

    memset(buf, '\0', MAX_PROC_NAME_LEN);

    rv = poll(fds, 1, 5000);
    if(rv > 0)
    {
          rv = read(proc_in_r_fd, buf, MAX_PROC_NAME_LEN);
          proc_dbg("rv = %d. \n", rv);
          if(rv <= 0)
          {
                close(proc_in_r_fd);
                close(proc_out_w_fd);
                CreateAndOpenReadWriteFifo();
                return;
          }
          
          if (strlen(buf))
             proc_dbg("Got a command %s len = %d\n", buf, strlen(buf));
          argument_list = strstr(buf,DELIMITER);
          if (argument_list)	  
          {
               component_length = strlen(buf) - strlen(argument_list);
               memcpy(component,buf, component_length);
               component[component_length] = '\0';
          }
          else
          {
               strcpy(component,buf);	  
          }
          if (strncmp(buf, CMD_LIST_ALL,strlen(CMD_LIST_ALL)))
          {
             FIND_ENTRY(item, buf);
             if (!item){
                char o_buf[] = "Component not found\n"
                   "1. The component might have unregistered. Try listall again\n"
                   "2. You might have mispelled the component name\n";
                proc_dbg("cmd not list all, item is NULL\n");
                write(proc_out_w_fd, o_buf, strlen(o_buf));
             }
             else
            {
                char *pOutputBuffer = NULL;       
                if ((item->entry.req_buf_size > 0) && (item->entry.req_buf_size <= MAX_OUTPUT_BUFFER))
                {
                    pOutputBuffer = (char *)malloc(item->entry.req_buf_size);
                    if (!pOutputBuffer)
                    {
                        char message[100];
                        proc_dbg("Memory allocation failed. Requested size = %d \n",item->entry.req_buf_size);
                        sprintf(message,"Memory allocation failed. Size requested %d \r\n",item->entry.req_buf_size);
                        write(proc_out_w_fd,message,strlen(message));
                        return;
                    }
                }
                else
                {
                    proc_dbg("Invalid buffer size : %d \n",item->entry.req_buf_size);
                    return;
                }

                memset(pOutputBuffer, '\0', item->entry.req_buf_size);
                proc_dbg("cmd not listall, item not null\n");   
                if (argument_list)
                {
                    /* In (argument_list+1), plus 1 is to skip the '#' */      
                    item->entry.read_hndlr(pOutputBuffer,item->entry.req_buf_size,(argument_list+1));
                }
                else
                {
                    item->entry.read_hndlr(pOutputBuffer,item->entry.req_buf_size,NULL);
                }
                write(proc_out_w_fd, pOutputBuffer, strlen(pOutputBuffer));
                free(pOutputBuffer);
            }
        }
        else
        {
             char o_buf[MAX_PROC_NAME_LEN * num_components];
             int buf_len = 0;
             PROC_REG_LIST *t = proc_list_head;
             proc_dbg("cmd is listall\n");
             memset(o_buf, '\0', MAX_PROC_NAME_LEN*num_components);
             while(t){
                buf_len += sprintf(o_buf + buf_len, "%s\n", t->entry.comp_name);
                t = t->next;
             }
             write(proc_out_w_fd, o_buf, buf_len);
        }

        /* We have to close and reopen the fifo fds. Otherwise, it is observed that
        poll is returning with a read event but the read call is returning zero bytes. 
        This is happening continously */
        close(proc_in_r_fd);
        close(proc_out_w_fd);
        CreateAndOpenReadWriteFifo();

    }
   return;
}

int CreateAndOpenReadWriteFifo(void)
{

   /* Remove the read fifo */           
   if(unlink(FIFO_IN_PATH) != 0){
      proc_dbg("unlinking the proc_in fifo failed\n");
   }else 
   proc_dbg("Successfully unlinked the FIFO_IN_PATH \n");

   /* Remove the write fifo */        
   if(unlink(FIFO_OUT_PATH) != 0){
      proc_dbg("unlinking the proc_out fifo failed\n");
   }else 
   proc_dbg("Successfully unlinked the FIFO_OUT_PATH \n");

   /* Create a fifo for reading the input of the user */         
   if(mkfifo(FIFO_IN_PATH, S_IRWXU | S_IRWXG | S_IRWXO) == -1){
      proc_dbg("mkfifo for %s failed, (%s)\n", FIFO_IN_PATH, strerror(errno));
      return -1;
   }else
      proc_dbg("mkfifo SUCCESSfull\n");
  
   /* Create a fifo for writing the output */ 
   if(mkfifo(FIFO_OUT_PATH, S_IRWXU | S_IRWXG | S_IRWXO) == -1){
      proc_dbg("mkfifo for %s failed, (%s)\n", FIFO_OUT_PATH, strerror(errno));
      return -1;
   }else
      proc_dbg("mkfifo SUCCESSfull\n");

   /* We have to mention O_NONBLOCK during open call. Otherwise open
   will block until some a process opens the same fifo for writing */
   proc_in_r_fd = open(FIFO_IN_PATH, O_RDONLY | O_NONBLOCK);
   if(proc_in_r_fd <= 0){
      proc_dbg("opening the readonly fifo failed. errno = %d (%s)\n",errno,strerror(errno));
   }else
      proc_dbg("read fd opened SUCCESSFULLy, fd = %d\n", proc_in_r_fd);

   /* Open the write fifo in both read/write mode. We are opening it in read/write mode because if
   we simply open in write mode, open will either block or will return with an error of -1 */
   proc_out_w_fd = open(FIFO_OUT_PATH, O_RDWR | O_NONBLOCK);
   if(proc_out_w_fd <= 0){
      proc_dbg("opening the %s failed, (%s)\n", FIFO_OUT_PATH, strerror(errno));
   }else
      proc_dbg("write fd opened SUCCESSFUllY fd = %d\n", proc_out_w_fd);

   return 1;
}


#else

int proc_register_hndlr(PROC_REGISTRY *reg){

return 0;

}
#endif /* STBS */


void DebugMonitorTask(void *d)
{
#if defined(SHIM_RUNTIME_DEBUG_SUPPORT) && !defined(STBS)
    CreateAndOpenReadWriteFifo();
#endif
    while (1)
    { 
#ifdef SHIM_RUNTIME_DEBUG_SUPPORT
        UpdateDebugConfigStatus();
#ifndef STBS
        proc_input_fn ();
#endif
#endif
        Update_RegisteredDebugConfigStatus();
    }
}

