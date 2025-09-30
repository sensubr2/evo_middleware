/**
 ******************************************************************************************* *
 * @file utils_proc.c
 *
 *    @brief This file contains implementaion of  <xproc.h> functions. These functions can be used to obtain
 *	the number of process running on the system and their pids, retrieve process related information
 *	& thread identifiers for a given process id and retrieve thread related information given a process 
 *	id and thread id.
 *
 *	P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *	The copyright of this document is vested in NDS Limited without
 *	whose prior written permission its contents must not be published,adapted
 *	or reproduced in any form or disclosed or issued to any third party.
  *
 *******************************************************************************************
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/
/*This file has to be compiled for linux platforms only, 
thats why below macro is introduced. CQ975835*/
#ifndef _PLATFORM_STBS 
#include <nds/xstd.h>
#include <nds/xstore.h>
#include <nds/xproc.h>


/* posix headers */
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <linux/version.h>
#if  LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,18)
#include <linux/sched.h>
#else
#include <sched.h>
#endif

/* private include */
#include <utils_priv_int.h>

#ifdef _STORAGE_UTILITIES_DEBUG
#include <stdio.h>

/*****************************************************************************/
/*** D E F I N I T I O N S ********************************************************/
/*****************************************************************************/

/**@name DEFINITIONS FOR DIRECTORIES
* Definitions For Directories
*/
/*@{*/
#define PROC_DIR "/proc/"
#define STAT_DIR "/stat"
#define TASK_DIR "/task/"
/*@}*/


/**@name DEFINITIONS FOR FUNCTION RETURN VALUES
* Definitions for function return values
*/
/*@{*/
#define SUCCESS 0
#define FAILURE -1
/*@}*/

/**@name DEFINITIONS FOR PRIORITY VALUE
* Definitions For priority value
*/
/*@{*/
#define PRIORITY_KNOWN 1
#define PRIORITY_UNKNOWN 0
/*@}*/

#define INVALID_PID 0
#define NO_STATE 0
#define ZERO_THREADS 0

/* Maximum size of the exe name.
   (Note: Max Size set as per struct task_struct)
*/
#define MAX_EXE_NAME_SIZE 16
/* Maximum file path size
*/
#define MAX_FILE_PATH  100

/**
******************************************************************
* @brief:Structure to store PID properties
*
* This structure is used by getPidProperties to return the pid 
* properties
*
******************************************************************
**/

typedef struct
{
  char result; /**< result: Store the result **/
  int pid; /**< Pid: Pid of the process **/
  char exename[MAX_EXE_NAME_SIZE];  /**< exename: Executable name of the process **/
  char state; /**< state: State of the process **/
  int numThreads; /**<numThreads: Number of Threads **/
} pidProperties;

/**
******************************************************************
* @brief:Structure to store Thread properties
*
* This structure is used by getTidProperties to return the tid 
* properties
*
******************************************************************
**/

typedef struct
{
  char result; /**< result: Store the result**/
  int32_t tid; /**< tid: Thread id of thread**/
  char threadState;/**< threadState: State of thread**/
  long int priority;/**< priority: Priority of the thread**/
  int policy;/**< policy: Policy of the thread**/
} tidProperties;

/*****************************************************************************/
/*** S T A T I C *************************************************************/
/*****************************************************************************/

/**
******************************************************************
*
* The getPidProperities() function returns properties for the process
* for the specified pid value. The properties of the process
* are extracted from the /proc/<Process ID>/stat file.
* 
* @param[in] pid The pid value for which the properties should be retrieved
* @see	xproc_get_proc_info()
* @see  pidProperties
* @return pidProperties - A structure which contains result and properties
*
*******************************************************************
**/
static pidProperties
getPidProperities (pid_t pid)
{
  char filepath[MAX_FILE_PATH];
  FILE *fd = NULL;
  pidProperties localPidProperties;

  OSI_UTILITIES_ENTER();
  
  /* Intialize each parameter of pidProperties to their default values */
  localPidProperties.result = FAILURE;
  localPidProperties.pid = INVALID_PID;
  bzero ((char *) localPidProperties.exename, MAX_EXE_NAME_SIZE);
  localPidProperties.state = XPROC_STATE_UNKNOWN;
  localPidProperties.numThreads = ZERO_THREADS;

  /* Open the /proc/<Process ID>/stat file to obtain the required information about
     the process */
  snprintf (filepath, sizeof (filepath), "%s%d%s", PROC_DIR, pid, STAT_DIR);
  fd = fopen (filepath, "r");

  /* If file could not opened ,set errno and return */
  if (fd == NULL)
    {
      OSI_UTILITIES_ERROR(("%s could not be opened. errno = %d", filepath,errno));
      errno = ENOTSUP;
      OSI_UTILITIES_EXIT(localPidProperties);
    }

  /*Relevant information i.e exenamem,state and number of threads information
     is extracted and the others are ignored */
  if (fscanf (fd, "%d (%16[^)]) %c"
	      "%*s %*s %*s %*s %*s"
	      "%*s %*s %*s %*s %*s "
	      "%*s %*s %*s %*s "
	      "%*s %*s %d ",
	      &localPidProperties.pid, localPidProperties.exename,
	      &localPidProperties.state, &localPidProperties.numThreads) == 4)
    {
      /* If all parameters are successfully extracted i.e. fscanf returns 4
         then set the result parameter to SUCCESS */
      localPidProperties.result = SUCCESS;
      OSI_UTILITIES_INFO(("Process properties are successfully extracted from %s.",filepath));
      OSI_UTILITIES_INFO(("pid = %d exeName = %s state = %c numThreads = %d.", \
              localPidProperties.pid,localPidProperties.exename,localPidProperties.state,localPidProperties.numThreads));
    }
  else
    {
      OSI_UTILITIES_ERROR(("Process properties could not be extracted from %s",
		   filepath));
      /* If parameters are not successfully extracted then set errno */
      errno = ENOTSUP;
    }

  fclose (fd);
  OSI_UTILITIES_EXIT(localPidProperties);
}

/**
******************************************************************
*
* The dirExists() function checks if directory exists under a given
* path
* 
* @param[in] path Path under which the directory should be searched
* @param[in] pid  The integer value of directory name which should be searched
* @see	xproc_get_proc_info()
* @return char: 0/-1.
* @return 0 is returned if the directory is found under path.Else,-1 is
* returned.
*
*******************************************************************
**/
static int
dirExists (char *path, int pid)
{
  char dirFound = FAILURE;
  struct stat buf;
  char pathName[MAX_FILE_PATH];


  OSI_UTILITIES_ENTER();

  bzero (pathName, MAX_FILE_PATH);
  sprintf (pathName, "%s%d", path, pid);

  /* If the directory could not opened, return error ENOTSUP */
  if (stat (pathName, &buf) != 0)
    {
      OSI_UTILITIES_ERROR(("%s Cannot be opened. errno = %d", pathName,errno));
      OSI_UTILITIES_EXIT(FAILURE);
    }

  /* Checking stat.st_mode entry to determine if "pid" is a directory */
  if (S_ISDIR ((uint32_t) buf.st_mode) != 0)
    {
      /* If directory found return SUCCESS else return FAILURE */
      dirFound = SUCCESS;
      OSI_UTILITIES_INFO(("%s%d directory is found.", path, pid));
    }
  else
    {
      OSI_UTILITIES_ERROR(("%s%d directory Cannot be found", path, pid));
    }

   OSI_UTILITIES_EXIT(dirFound);
}

/**
******************************************************************
*
* @brief The get_proc_state() function maps the state of process/thread 
* returned by the proc file system to either Runnable,Zombie or 
* Unknown.
*
* The proc file system returns the state as one character from the 
* string "RSDZTW".
* -R is running
* -S is sleeping in  an  interruptible wait
* -D  is  waiting in uninterruptible disk sleep
* -T is traced or stopped (on a signal) 
* -W is paging
* -Z is zombie
* For the client application, states 'RSTDW' are to be
* treated as runnable states and 'Z' is to be treated as zombie state.
*
* @param[in] procState State of the process/thread as returned by proc
* filesystem
* @see	xproc_get_proc_info()
* @return uint32_t: State of the process as either Runnable,Zombie 
* 	or Unknown.
*
*******************************************************************
**/

static uint32_t
get_proc_state (char procState)
{
  uint32_t state;

  OSI_UTILITIES_ENTER();

  switch (procState)
    {
    case 'R':
    case 'S':
    case 'D':
    case 'T':
    case 'W':
      state = XPROC_STATE_RUNNABLE;
      break;
    case 'Z':
      state = XPROC_STATE_ZOMBIE;
      break;
    default:
      state = XPROC_STATE_UNKNOWN;
	  break;
    }
   OSI_UTILITIES_INFO(("state = %d procState = %c",state,procState));
   OSI_UTILITIES_EXIT(state);
}

/**
******************************************************************
*
* The getTidProperities() function returns properties for the thread
* for which the pid value and thread id is passed.The properties of the 
* thread are extracted from the /proc/<Process ID>/task/<task ID>/stat file.
* 
* @param[in] pid Pid value of process containing the thread for which properties
*	     will be retrieved.
* @param[in] tid thread id value of thread for which properties will be retrieved.
* @see	xproc_get_proc_info()
* @see  tidProperties
* @return tidProperties - A structure which contains result and properties
* and result of the response
*
*******************************************************************
**/
static tidProperties
getTidProperites (pid_t pid, int32_t tid)
{
  char filepath[MAX_FILE_PATH];
  FILE *fd;
  tidProperties localTidProperties;

  OSI_UTILITIES_ENTER();

  localTidProperties.result = FAILURE;
  snprintf (filepath, sizeof (filepath), "%s%d%s%d%s", PROC_DIR, pid,
	    TASK_DIR, tid, STAT_DIR);
		
  memset( &localTidProperties, 0 , sizeof(tidProperties));

  /* Open the stat file for the specifed task id in read only mode */
  fd = fopen (filepath, "r");

  /* If file cannot be opened set errno and return */
  if (fd == NULL)
    {
      OSI_UTILITIES_ERROR(("%s file could not opened. errno = %d", filepath,errno));
      errno = ENOTSUP;
      OSI_UTILITIES_EXIT(localTidProperties);
    }

  /* Extract the tid, thread state, priority and policy from stat file 
     depending on their offset in the stat file.Ignore the other parameters
     which are not required! */
  if ((fscanf (fd,
	       "%d (%*16[^)]) %c" "%*s %*s %*s %*s %*s" "%*s %*s %*s %*s %*s "
	       "%*s %*s %*s %*s " "%ld %*s " "%*s " "%*s " "%*s " "%*s "
	       "%*s " "%*s %*s %*s %*s %*s %*s " "%*s %*s %*s %*s "
	       "%*s %*s %*s " "%*s %*s " "%*s %u", &localTidProperties.tid,
	       &localTidProperties.threadState, &localTidProperties.priority,
	       &localTidProperties.policy)) == 4)
    {
      /* If all parameters are successfully extracted i.e. fscanf returns 4
         then set the result parameter to SUCCESS */
      localTidProperties.result = SUCCESS;
      OSI_UTILITIES_INFO(("Thread properties are successfully extracted from %s.",filepath));
      OSI_UTILITIES_INFO(("tid = %d threadState = %c priority = %ld policy = %u",  \
                          localTidProperties.tid,localTidProperties.threadState,  \
                          localTidProperties.priority,localTidProperties.policy));
    }
  else
    {
      OSI_UTILITIES_ERROR(("Thread properties could not be extracted from %s",
		   filepath));
      /* If parameters are not successfully extracted then set errno */
      errno = ENOTSUP;
    }

  fclose (fd);
  OSI_UTILITIES_EXIT(localTidProperties);
}


/**
******************************************************************
*
* The get_task_policy() function maps the policy of the task as
* returned by the proc file system to either RR, FIFO or OTHER.
* 
* @param[in] systemPolicy Policy of task as returned by proc
* file system.
* @see	xproc_get_thread_info()
* @return int :  Mapped policy of the task
*
*******************************************************************
**/
static int
get_task_policy (int systemPolicy)
{
  int userPolicy;

  OSI_UTILITIES_ENTER();

  switch (systemPolicy)
    {
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,18)
    case SCHED_BATCH:
    case SCHED_NORMAL:
#else
    case SCHED_OTHER:
#endif
      userPolicy = XPROC_SCHED_POLICY_OTHER;
      break;
    case SCHED_FIFO:
      userPolicy = XPROC_SCHED_POLICY_FIFO;
      break;
    case SCHED_RR:
      userPolicy = XPROC_SCHED_POLICY_RR;
      break;
    default:
      userPolicy = XPROC_SCHED_POLICY_UNKNOWN;
	  break;
    }
    OSI_UTILITIES_INFO(("userPolicy = %d systemPolicy = %d",userPolicy,systemPolicy));
    OSI_UTILITIES_EXIT(userPolicy);
}

/**
******************************************************************
*
* @brief The updateThreadIDs() function returns the Thread ids of 
* threads of a specified process.
*
* Each thread has a  entry /proc/<Process id>/task/ directory with
* the directory name as the thread id. Reading all the numbered 
* entries in the aforementioned directory provides us with all thread
* ids for the specified pid. All thread ids are returned in the buffer
* (tidBuf) and the number of thread ids returned are not more than 
* buffer length (tidBufLen), even if more threads are avaiable.
*
* @param[in] pid : pid of the Process for which the
*		 threads ids will be returned.
* @param[in] numThreads : The number of threads for the process.
* @param[out] tidBuf : Buffer area to store all thread ids. 
* @param[in] tidBufLen : Number of thread ids that can be stored in 
*		tidBuf
* @see	xproc_get_proc_info()
* @return char 0/-1
* 0 indicates that buffer tidBuf have been successfully updated with
* with the thread ids and -1 indicates that the thread ids could not
* be updated successfully.
*
*******************************************************************
**/
static char
updateThreadIDs (int pid, uint32_t * numThreads, uint32_t * tidBuf,
		 uint32_t tidBufLen)
{
  DIR *pDirTid = NULL;
  struct dirent *pdirEntryTid = NULL;
  char path[MAX_FILE_PATH];
  int cThreads = 0;

  OSI_UTILITIES_ENTER();

  bzero (path, MAX_FILE_PATH);
  snprintf (path, sizeof (path), "%s%d%s", PROC_DIR, pid, TASK_DIR);

  /* Open /proc/<process id>/task directory */
  pDirTid = opendir (path);

  if (pDirTid == NULL)
    {
      OSI_UTILITIES_ERROR(("%s Directory could not opened. errno = %d", path,errno));
      errno = EINVAL;
       OSI_UTILITIES_EXIT(FAILURE);
    }
  else
  {
     OSI_UTILITIES_INFO(("Able to open %s Directory.",path));
  }

  memset (tidBuf, 0, sizeof (uint32_t) * tidBufLen);

  /*Loop all the directory entries and find all thread ids. */
  while (NULL != (pdirEntryTid = readdir (pDirTid)))
    {
      if (strspn (pdirEntryTid->d_name, "0123456789") ==
	  strlen (pdirEntryTid->d_name))
	/* Checking for numbered directories */
	{
	  /* Only tidBufLen entries of thread ids should be copied. */
	  if (cThreads < tidBufLen)
	    {
	      tidBuf[cThreads] = (uint32_t) atoi (pdirEntryTid->d_name);
              OSI_UTILITIES_INFO(("Thread[%d]_id = %d",cThreads,tidBuf[cThreads]));                          	        
	    }
	  cThreads++;
	}
    }

  OSI_UTILITIES_INFO(("Number of threads: Active = %d Requested = %d",cThreads,tidBufLen));

  *numThreads = cThreads;
  closedir (pDirTid);
   OSI_UTILITIES_EXIT(SUCCESS);
}


/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/
/*****************************************************************************/

/**
******************************************************************
*
* @brief The xproc_get_pids() function returns the number of 
* processes running on the system and their pids.
*
* This includes not just client processess but also all non-client
* processess as well. The client may call the function with bufsize 
* set to 0 to find out how many processes are currently available, 
* then again with a buffer large enough to store at least this many 
* PIDs. The client can then check the return value to ensure that the
* buffer was still large enough, since new processess may have been 
* created between the two calls to xproc_get_pids.
* 
* @param[out] buf Pointer to an array where the PIDs of active processess
* are stored on exit. Shall be NULL if bufSize is zero.
* @param[in] bufSize The number of pid_t elements in the array that buf points to.
* @param[out] numProcs The number of active process on the system.
* @see	xproc_get_proc_info()
* @see  xproc_get_thread_info()
* @return 0/-1
* @return 0 indicates success and -1 indicates error with the errno set to one of 
* following error conditions:
* @return ENOMEM:Insufficient memory to complete the operation.
* @return ENOTSUP:The underlying operating system does not support
* the discovery and enumeration of other running threads.
*
*******************************************************************
**/
int32_t
xproc_get_pids (pid_t * buf, uint32_t bufSize, uint32_t * numProcs)
{
  DIR *pDir = NULL;
  struct dirent *pdirEntry = NULL;
  int numProcess = 0;
  int32_t result = FAILURE;

  OSI_UTILITIES_ENTER();
  
   display_baseline_version();
   
  /* Open /proc/ directory */
  pDir = opendir (PROC_DIR);
  /* If the directory could not opened, return error ENOTSUP */
  if (pDir == NULL)
    {
      OSI_UTILITIES_ERROR(("%s Directory could not be opened. errno = %d", PROC_DIR,errno));
      errno = ENOTSUP;
      OSI_UTILITIES_EXIT(result);
    }
  else
    {
      OSI_UTILITIES_INFO(("Able to open %s Directory. ",PROC_DIR));
    }

  /* If bufsize is set to 0, count of active Processess should only be returned to the client */
  if (bufSize == 0)
    {
      /* Count the number of processess currently running on the system */
      OSI_UTILITIES_INFO(("Count the number of processess currently running on the system"));
      while (NULL != (pdirEntry = readdir (pDir)))	/* Reading /proc/ entries */
	{
	  /* Checking for numbered directories */
	  if (strspn (pdirEntry->d_name, "0123456789") ==
	      strlen (pdirEntry->d_name))
	    {
	      numProcess++;
	    }
	}
      OSI_UTILITIES_INFO(("number of active processes = %d",numProcess));
      /* Copy the number of active processess and set result to SUCCESS */
      *numProcs = numProcess;
      closedir (pDir);
      result = SUCCESS;
      OSI_UTILITIES_EXIT(result);
    }

  /*If bufSize is not zero, Count the number of active processes* and compute response.If
     buffer Size is less than the number  */

  /* Reading /proc/ entries */
  while (NULL != (pdirEntry = readdir (pDir)))
    {
      /* Checking for numbered directories */
      if (strspn (pdirEntry->d_name, "0123456789") ==
	  strlen (pdirEntry->d_name))
	{
	  /* If buffer size is greater then number of processess currently running on 
	     the system, copy the pids to ouput buffer. */
	  if (bufSize > numProcess)
	    {
	      buf[numProcess] = atoi (pdirEntry->d_name);
	    }
	  numProcess++;
	}
    }
  OSI_UTILITIES_INFO(("bufSize(User Allocated Buffer size) = %d number of active processes = %d",bufSize,numProcess));
  if (bufSize < numProcess)
    {
      /*If enough buffer space is not available to copy all active PIDs, set the errno */
      errno = ENOMEM;
      OSI_UTILITIES_ERROR(("Enough memory is not available to store all active PIDs"));

    }
  else
    {
      /*If enough buffer space is available to copy all active PIDs, set result to success */
      result = SUCCESS;
      OSI_UTILITIES_INFO(("All active PIDs are successfully copied."));
    }

  *numProcs = numProcess;
  closedir (pDir);
  OSI_UTILITIES_EXIT(result);
}

/**
******************************************************************
*
* @brief
 The xproc_get_proc_info() function returns the information of 
* a specified process.
*
* The client may call xproc_get_proc_info() once with nameBufLen and
* tidBufLen set to 0, to find out how long the name of the process is
* and how many threads the process contains, then again with buffers 
* large enough for these details. The client can then check the return
* values to ensure that the buffer were still large enough, since new 
* process can be created between the two calls to the function.
*
* @param[in] pid : The pid of the Process to retrieve the information
* for.
* @param[out] nameBuf : Pointer to the structure containing the bytes
* in the process name. This pointer will be NULL if nameBufLen is 0.
* On return, contains up to nameBufLen bytes of the process name.This
* buffer shall contain no more than nameBufLen bytes,even if more is 
* available.
* @param[in] nameBufLen : The length in the bytes of the buffer pointer
* by nameBuf
* @param[out] tidBuf : Pointer to the structure containing the TIDs
* in this process. This pointer will be NULL if tidBufLen is 0.
* On return, contains up to tidBufLen thread identifiers.The buffer 
* shall contain no more than tidBufLen bytes, even if more threads
* are known.
* @param[in] tidBufLen : The number of 	uint32_t entries in tidBuf.
* @param[out] procState : One of the XPROC_STATE_* constants indicating
* the overall state of the process.Shall not be XPROC_STATE_UNKNOWN 
* unless the underlying operating system does not make the overall state
* of the process available.
* @param[out] nameLen: The actual length of the process name.If greater 
* than nameBufLen this indicates that the process name has been truncated 
* in nameBuf.
* @param[out] numThreads: The actual number of threads in this process.If
* greater than tidBufLen this indicates that there was not enough room in 
* tidBuf to store all TIDs for this process.
* @see	xproc_get_thread_info()
* @see xproc_get_pids()
* @return int32_t 0/-1
* @return 0 indicates Success and -1 indicates an error, with the
* errno set to one of the following conditions:
* ENOMEM : Insufficient memory to complete the operation.
* EINVAL : There is no process with the given PID.
* ENOTSUP : The underlying operating system does not support the 
* enumeration of the threads contained within another process.
*
*******************************************************************
**/
int32_t
xproc_get_proc_info (pid_t pid,
		     uint8_t * nameBuf, uint32_t nameBufLen,
		     uint32_t * tidBuf, uint32_t tidBufLen,
		     uint32_t * procState, uint32_t * nameLen,
		     uint32_t * numThreads)
{
  pidProperties pidProp;
  char bytes2Copy = 0;
  int32_t result = FAILURE;

  OSI_UTILITIES_ENTER();

   display_baseline_version();
   
  if(!procState || !nameLen || !numThreads)
  {
    OSI_UTILITIES_ERROR(("null Input"));
    OSI_UTILITIES_ASSERT();
  }

  /* Intialize each parameter of pidProperties to their default values */
  pidProp.result = (char)FAILURE;
  pidProp.pid = INVALID_PID;
  bzero (pidProp.exename, MAX_EXE_NAME_SIZE);
  pidProp.state = NO_STATE;
  pidProp.numThreads = ZERO_THREADS;

  /* Checking if directory exists */
  if (dirExists (PROC_DIR, pid) != 0)
    {
      /** Pid not found**/
      OSI_UTILITIES_ERROR(("%s%d Directory does not exists.", PROC_DIR, pid));
      errno = EINVAL;
      OSI_UTILITIES_EXIT(result);
    }

  /* If Pid found, get Pid Properties */
  pidProp = getPidProperities (pid);
  if (pidProp.result == (char)FAILURE)
    {
      OSI_UTILITIES_ERROR(("Properties for PID:%d could not be retrieved", pid));
      errno = EINVAL;
      OSI_UTILITIES_EXIT(result);
    }

  /* Copy the actual name of the executable and the proc state to output 
     variables nameLen and procState respectively */
  *nameLen = strlen (pidProp.exename);
  *procState = get_proc_state (pidProp.state);
  *numThreads = pidProp.numThreads;
  /*
     If nameBufLen is not zero, then update the executable name
   */
  if (nameBufLen)
    {
      /*
         If the actual string length of execuatable is greater then 
         buffer length, then copy only bytes equal to buffer length. 
         Otherwise,copy the entire executable name.
       */
      bzero (nameBuf, nameBufLen);
      if (strlen (pidProp.exename) > nameBufLen)
	{
	  bytes2Copy = nameBufLen;
	}
      else
	{
	  bytes2Copy = strlen (pidProp.exename);
	}
      
      OSI_UTILITIES_INFO(("updating the executable name. exename = %s bytes2Copy = %d nameBufLen = %d", \
                           pidProp.exename,bytes2Copy,nameBufLen));
      memcpy (nameBuf, pidProp.exename, bytes2Copy);
    }
  /* If tidBufLen is not zero, tidBuf should be updated with thread ids */
  if (tidBufLen)
    {
      if (updateThreadIDs (pid, numThreads, tidBuf, tidBufLen) != SUCCESS)
	{
	  OSI_UTILITIES_ERROR(("updateThreadIDs failed."));
          OSI_UTILITIES_EXIT(result);
	}
    }


  /* Set the error code if the buffer allocated for name or tids were smaller */
  if (nameBufLen && (*nameLen > bytes2Copy))
    {
      errno = ENOMEM;
      OSI_UTILITIES_ERROR(("buffer allocated for name was smaller. nameLen = %d bytes2Copy = %d", \
                            *nameLen,bytes2Copy));
    }
  else if (tidBufLen && (*numThreads > tidBufLen))
    {
      errno = ENOMEM;
      OSI_UTILITIES_ERROR(("buffer allocated for tids was smaller. numThreads = %d tidBufLen = %d", \
                            *numThreads,tidBufLen));
    }
  else
    {
      result = SUCCESS;
      OSI_UTILITIES_INFO(("xproc_get_proc_info is success."));
    }
  OSI_UTILITIES_INFO(("pid = %d, nameBufLen = %d, tidBufLen = %d, procState = %d, nameLen = %d, numThreads = %d", \
	pid,nameBufLen,tidBufLen,*procState,*nameLen,*numThreads));
  OSI_UTILITIES_EXIT(result);
}

/**
******************************************************************
*
* @brief The xproc_get_thread_info() function returns information
* about a specified thread.
*
* The function provides thread parameters : thread state, policy of 
* the thread execution and priority of the thread.
* 
* @param[in] pid The PID of the process containing the thread to retrieve
*	the information for.
* @param[in] tid The TID of the thread to retrieve the information for.
* @param[out] threadState One of the XPROC_STATE_* constants indicating 
* the state of the thread. Shall not be XPROC_STATE_UNKNOWN unless the
* underlying operating system does not make this information  available.
* @param[out] priorityKnown Whether the thread priority is available.If 1,
* value returned by priority parameter is valid. If 0,the underlying 
* operating system does not provide the current priority of the thread 
* and the value returned in the priority parameter should be ignored.
* @param[out]  priority The thread priority level as would be returned by 
* the function pthread_attr_setschedparam().Only valid if priorityKnown is 1.
* @param[out] policy One of the XPROC_SCHED_POLICY_* constants indicating the
* scheduling policy the thread is running under.
* @see	xproc_get_pids()
* @see  xproc_get_thread_info()
* @return 0/-1
* @return 0 indicates success and -1 indicates error with the errono set to one of 
*		following error conditions:
* @return ENOMEM:Insufficient memory to complete the operation.
* @return EINVAL: The specified thread does not exists.
*
*******************************************************************
**/

int32_t
xproc_get_thread_info (pid_t pid, uint32_t tid,
		       uint32_t * threadState,
		       uint8_t * priorityknown, int *priority, int *policy)
{
  tidProperties tidProp1;
  int32_t result = FAILURE;
  char pathname[MAX_FILE_PATH];

  OSI_UTILITIES_ENTER();

  if(!threadState || !priorityknown || !priority || !policy)
  {
    OSI_UTILITIES_ERROR(("null Input."));
    OSI_UTILITIES_ASSERT();
  }
  /* Set thread state, policy known and policy to unknown value */
  *threadState = XPROC_STATE_UNKNOWN;
  *priorityknown = PRIORITY_UNKNOWN;
  *policy = XPROC_SCHED_POLICY_UNKNOWN;

  /*Check if the process exists i.e.directory of the name "pid" exists in the /proc directory */
  if (dirExists (PROC_DIR, pid))
    {
      OSI_UTILITIES_ERROR(("%s%d directory could not be opened", PROC_DIR, pid));
      errno = EINVAL;
      OSI_UTILITIES_EXIT(result);
    }

  /*Check if the thread exists i.e.directory of the name "tid" exists in the /proc/pid/task/ directory */
  snprintf (pathname, sizeof (pathname), "%s%d%s", PROC_DIR, pid, TASK_DIR);
  if (dirExists (pathname, tid))
    {
      OSI_UTILITIES_ERROR(("%s%d directory could not be opened", pathname, tid));
      errno = EINVAL;
      OSI_UTILITIES_EXIT(result);
    }

  /* Obtain thread properties */
  tidProp1 = getTidProperites (pid, tid);
  /* If thread details cannot be obtained return FAILURE */
  if (tidProp1.result == (char)FAILURE)
    {
      OSI_UTILITIES_ERROR(("Could not retrieve properties for thread id:%s%d",
		   pathname, tid));
      OSI_UTILITIES_EXIT(result);
    }

  /* Set the thread state as expected by the client */
  *threadState = get_proc_state (tidProp1.threadState);
  /* If no priority is set, then set the priorityKnown as unknown.
     If priority is available, then set the prioriyKnown as known and 
     set the priority */

  /*Set the thread policy as expected by the client */
  *policy = get_task_policy (tidProp1.policy);

  *priorityknown = PRIORITY_KNOWN;
  *priority = (int) tidProp1.priority;

  /*If the scheduling policy is real-time i.e. FIFO or RR, priority 
     is negated scheduling priority, minus one; that is, a num‐
     ber in the range -2 to -100, corresponding to real-time priorities 1 to 99. */
  if ((*policy == SCHED_RR) || (*policy == SCHED_FIFO))
    {
      *priority = -(*priority + 1);
    }
  OSI_UTILITIES_INFO(("pid = %d, tid = %d, threadState = %d, priorityknown = %d, priority = %d, policy = %d", \
                       pid,tid,*threadState,*priorityknown,*priority,*policy));

  result = SUCCESS;
  OSI_UTILITIES_EXIT(result);
}

#else

int32_t xproc_get_pids (pid_t * buf, uint32_t bufSize, uint32_t * numProcs)
{ 
	OSI_UTILITIES_ERROR(("STUBBED FUNCTION")); 
	return -1;
}

int32_t xproc_get_proc_info (pid_t pid,
			     uint8_t * nameBuf, uint32_t nameBufLen,
			     uint32_t * tidBuf, uint32_t tidBufLen,
			     uint32_t * procState, uint32_t * nameLen,
			     uint32_t * numThreads)
{ 
	OSI_UTILITIES_ERROR(("STUBBED FUNCTION"));
	return -1;
}

int32_t xproc_get_thread_info (pid_t pid, uint32_t tid,
			       uint32_t * threadstate,
			       uint8_t * priorityknown, int *priority,
			       int *policy)
{ 
	OSI_UTILITIES_ERROR(("STUBBED FUNCTION"));
	return -1;
}

#endif /* end of _STORAGE_UTILITIES_DEBUG */
#endif
