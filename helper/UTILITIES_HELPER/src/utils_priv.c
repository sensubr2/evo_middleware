/**
 * @file    utils_priv.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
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

 /********************************************************************************/
/*** I N C L U D E S *********************************************************/
/********************************************************************************/
/********************************************************************************/
/*This file has to be compiled for linux platforms only, 
thats why below macro is introduced. CQ975835*/
#ifdef _STORAGE_UTILITIES_DEBUG
#include <stdio.h>
#endif
#if defined(__linux__)  || defined(STBS)
/* storage headers */
#include <nds/xprivs.h>

/* posix headers */
#ifdef __linux__
#include <linux/version.h>
#endif
#include<stdlib.h>
#include <sys/types.h>
#include<errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>
#include <string.h>


#ifdef __linux__
#include <syscall.h>
#include <pwd.h>
#include <grp.h>
#include <sys/prctl.h>
#undef _POSIX_SOURCE
#include <linux/capability.h>
#include <linux/prctl.h>
#endif

/* private include */
#include <utils_priv_int.h>

/*****************************************************************************/
/*** D E F I N I T I O N S ********************************************************/
/*****************************************************************************/

void display_baseline_version(void);

#if !defined(__linux__)

#define COMPILE_PRIVILEGE_STUBS

#else

#define NDS_USER_GROUP_MAX_LENGTH  7

#define NDS_MW_NAME  "NDS_MW"
#define INVALID_USER_ID 0

typedef struct _nds_user_mapping_s
{
   char *name;
   uid_t id;
}_nds_user_mapping_t;


#ifdef NDS_MW_GID
#define NDS_MW_ID NDS_MW_GID
#else
#ifndef _STORAGE_NDS_MW_GID
#define NDS_MW_ID  10000
#else      
#define NDS_MW_ID  _STORAGE_NDS_MW_GID
#endif /*_STORAGE_NDS_MW_GID*/
#endif /*NDS_MW_GID*/

#ifdef NDS_USER_UID
#define _STORAGE_NDS_USER_UID NDS_USER_UID
#else
#define _STORAGE_NDS_USER_UID 10001
#endif

#ifdef NDS_USER_MAX
#define _STORAGE_NDS_USER_MAX NDS_USER_MAX
#else
#define _STORAGE_NDS_USER_MAX 100
#endif

#define NDS_USER_LIST "NDS_U"

extern int capset(cap_user_header_t header, cap_user_data_t data);
extern int capget(cap_user_header_t header, const cap_user_data_t data);

#ifndef CAP_TO_MASK
#define CAP_TO_MASK(x) ((uint32_t)(((uint32_t)1) << ((uint32_t)(x))))
					   
#endif

/** @name DEFINITIONS FOR PRIVILEGES
 */
/*@{*/
/*Spec maps privileges like below.*/
#define PRIVILEGE_NETWORK (CAP_TO_MASK(CAP_NET_ADMIN) |CAP_TO_MASK(CAP_NET_BIND_SERVICE) \
                      | CAP_TO_MASK(CAP_NET_BROADCAST) |CAP_TO_MASK(CAP_NET_RAW))
#define PRIVILEGE_TIME CAP_TO_MASK(CAP_SYS_TIME)
#define PRIVILEGE_SCHEDULING CAP_TO_MASK(CAP_SYS_NICE)
#define PRIVILEGE_USB	(CAP_TO_MASK(CAP_NET_ADMIN) |  CAP_TO_MASK(CAP_SYS_RAWIO) | CAP_TO_MASK(CAP_MKNOD))/*CAP_MKNOD capability was added so that Hotplug Helper can create device nodes*/

#ifdef _CAP_SYS_RESOURCE_REQUIRED
#define PRIVILEGE_DISK (CAP_TO_MASK(CAP_SYS_ADMIN) | CAP_TO_MASK(CAP_SYS_RAWIO) | CAP_TO_MASK(CAP_CHOWN) | CAP_TO_MASK(CAP_SYS_RESOURCE) | CAP_TO_MASK(CAP_MKNOD)) /* CAP_SYS_RAWIO is needed for SG_IO */
#else
#define PRIVILEGE_DISK (CAP_TO_MASK(CAP_SYS_ADMIN) | CAP_TO_MASK(CAP_SYS_RAWIO) | CAP_TO_MASK(CAP_CHOWN) | CAP_TO_MASK(CAP_MKNOD)) /* CAP_SYS_RAWIO is needed for SG_IO */
#endif
/*@}*/
#define PRIVILEGE_POWER (CAP_TO_MASK(CAP_SYS_BOOT))

void priv_get_user_and_group_id(void);
static inline int priv_setresuid(uid_t newuid);
static inline int priv_setresgid(uid_t newgid);
uid_t get_nds_user_id(const char * const user_name);
int32_t priv_setuid(const char * const user_name);
int32_t priv_setgid(const char *  const group_name);
#endif

/**@name DEFINITIONS FOR FUNCTION RETURN VALUES
* Definitions for function return values
*/
/*@{*/
#define SUCCESS 0
#define FAILURE -1
/*@}*/


/********************************************************************************/
/*** E X T E R N *************************************************************/
/********************************************************************************/

/********************************************************************************/
/*** S T A T I C ***************************************************************/
/********************************************************************************/

/********************************************************************************/
/*** P U B L I C  I N T E R F A C E ****************************************/
/********************************************************************************/
/*
4.34.4	Profiling and Operating System Support
The functionality outlined in this work package is heavily operating system dependent, and we may
require different implementations of the helper OS utility library on a per-OS basis in the future.
Currently, we require a Linux implementation for our platforms, but in order to ease transition to
other Operating Systems, a null version of the library should also be implemented. 
*/
#ifdef COMPILE_PRIVILEGE_STUBS
int32_t xprivs_switch_user(const char * const user_name,const char *  const group_name)
{
   OSI_UTILITIES_ENTER();
   OSI_UTILITIES_INFO(("Using the STUB version."));
   OSI_UTILITIES_EXIT(FAILURE); 
}

int32_t xprivs_set_privileges(const uint32_t required_privs) 
{
   OSI_UTILITIES_ENTER();
   OSI_UTILITIES_INFO(("Using the STUB version."));
   OSI_UTILITIES_EXIT(FAILURE);
}

int32_t xprivs_get_privileges( uint32_t * const current_privs)
{
   OSI_UTILITIES_ENTER();
   OSI_UTILITIES_INFO(("Using the STUB version."));
   OSI_UTILITIES_EXIT(FAILURE);
}

#else

/********************************************************************************/
/*** P R I V A T E   F U N C T I O N S ****************************************/
/********************************************************************************/
#if defined (_STORAGE_UTILITIES_DEBUG)
void priv_get_user_and_group_id(void)
{
   uid_t ruid,euid,suid;
   uid_t rgid,egid,sgid;
   int ret;

   OSI_UTILITIES_ENTER();

   ruid = euid = suid = 0;
   ret =  getresuid(&ruid,&euid,&suid);
   if(ret == 0)
   {
      OSI_UTILITIES_INFO(("getresuid is success. ruid = %d euid = %d suid = %d",ruid,euid,suid));
   }
   else
   {
      OSI_UTILITIES_ERROR(("getresuid id failed. errno = %d",errno));
   }   
   rgid = egid = sgid =0;  
   ret = getresgid(&rgid,&egid,&sgid);
   if(ret == 0)
   {
      OSI_UTILITIES_INFO(("getresgid is success. rgid = %d egid = %d sgid = %d",rgid,egid,sgid));
   }
   else
   {
      OSI_UTILITIES_ERROR(("getresgid id failed. errno = %d",errno));
   }
}
#endif


uid_t get_nds_user_id(const char * const user_name)
{
   int x = 0;
   const char *p;
   uid_t user_id;
   
   if(strncasecmp(NDS_USER_LIST,user_name,5)!=0)
      {
         return INVALID_USER_ID;
      }

    /*Remove "NDS_U" from the user name and get only the number*/ 	  
	p = user_name + 5;
	x = atoi(p);
	
	if(((x) == 0) || ((x) > (_STORAGE_NDS_USER_MAX)))
	{
      OSI_UTILITIES_INFO(("Utilities helper currently supports only %d users, user number = %d",_STORAGE_NDS_USER_MAX,x));
	  return INVALID_USER_ID;
   }
	
	user_id = _STORAGE_NDS_USER_UID + x -1;

   return user_id;
}

/**
 ******************************************************************************
 * @brief The function should set the user ID of the process to the user that is  requested.
 * The function should set the user ID of the process to the user that is  requested.
 * 
 * Note - It is absolutely essential that the process cannot switch context back to the superuser
 * by any means after this call completes. Some OSs use the concept of saved  user
 * IDs which can  be recalled, and which render all the work within this package useless. 
 * See the Linux Implementation Notes for further details.
 *
 * @param[in] user_name - set the process to the this user
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t priv_setuid(const char * const user_name)
{
   int ret;
   uid_t uid;

   
   OSI_UTILITIES_ENTER();

   if( strlen(user_name) > NDS_USER_GROUP_MAX_LENGTH) 
   {
      OSI_UTILITIES_ERROR(("Invalid input: user_name:%s",user_name));
      errno = EPERM;   	  	
      OSI_UTILITIES_EXIT(FAILURE);
   }

/*MSCQ1109393:  The mapping(between user and geroup accounts with their ids) will be hardcoded inside the Helper code
   as per the rootfs  requirements. To obtain the uid/gid we will no-longer be calling any system calls like getpwnam(3)
   and getgrnam(3).
*/
   /*Get User ID from user name*/
   uid = get_nds_user_id(user_name);   
   if(uid == INVALID_USER_ID)
   {
      OSI_UTILITIES_ERROR(("Invalid user_name:%s",user_name));
      errno = EPERM;   	  	
      OSI_UTILITIES_EXIT(FAILURE);
   }   

   /* Inform kernel not to drop capabilities on setuid()
   Note: Only Permitted set will be retained. Effective and Inheritance set will be cleared.*/

   ret = prctl(PR_SET_KEEPCAPS, 1);
   if ( ret < 0)
   {
      OSI_UTILITIES_ERROR(("prctl(PR_SET_KEEPCAPS) failed: errno = %d",errno));    
      errno = EPERM;	  
      OSI_UTILITIES_EXIT(FAILURE);
   }
   else
   {
      OSI_UTILITIES_INFO(("prctl(PR_SET_KEEPCAPS) is sucess."));   
   }
   
#if defined (_STORAGE_UTILITIES_DEBUG)
   /*verfiy user and group IDs before modified.*/
   priv_get_user_and_group_id(); 
#endif  

   /*set process real and effective user ID*/
   /* Note: As we laredy called prctl(), Only Permitted set will be retained. 
      Effective and Inheritance set will be cleared.*/
#ifdef UTILS_USE_LIBC_SETUID
/*
	This code is kept under the macro just in case the older method is required for some projects (may be Evolution) for the safer side.
	This macro will not be enabled by default.
*/
   ret = setresuid(uid,uid,uid);
#else
   ret = priv_setresuid(uid);
#endif

   if(ret == 0)
   {
      OSI_UTILITIES_INFO(("setreuid is success."));
   }
   else
   {
      OSI_UTILITIES_ERROR(("setreuid id failed. errno = %d",errno));
      errno = EPERM;	  
      OSI_UTILITIES_EXIT(FAILURE);
   }

#if defined (_STORAGE_UTILITIES_DEBUG)
   /*verfiy user and group IDs after modification.*/
   priv_get_user_and_group_id();
#endif  

   OSI_UTILITIES_EXIT(SUCCESS);
}

/**
 ******************************************************************************
 * @brief The function should set the group ID of the process to the group requested.
 * The function should set the group ID of the process to the group requested.
 * 
 * Note - It is absolutely essential that the process cannot switch context back to the superuser
 * by any means after this call completes. Some OSs use the concept of saved  group
 * IDs which can  be recalled, and which render all the work within this package useless. 
 * See the Linux Implementation Notes for further details.
 *
 * @param[in] group_name - set the process to the this group
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t priv_setgid(const char *  const group_name)
{
   int ret;
   gid_t gid;
   
   OSI_UTILITIES_ENTER();

   if( strlen(group_name) > NDS_USER_GROUP_MAX_LENGTH)
   {
      OSI_UTILITIES_ERROR(("Invalid input:  group_name:%s",group_name));
      errno = EPERM;   	  	
      OSI_UTILITIES_EXIT(FAILURE);
   }

/*MSCQ1109393:  The mapping(between user and geroup accounts with their ids) will be hardcoded inside the Helper code
   as per the rootfs  requirements. To obtain the uid/gid we will no-longer be calling any system calls like getpwnam(3)
   and getgrnam(3).
*/
    /*Get Group ID from group name*/
   if(strcasecmp(group_name, NDS_MW_NAME) == 0)
   {
      gid = NDS_MW_ID;		 
   }
   else
   {
      OSI_UTILITIES_ERROR(("Invalid group_name:%s",group_name));
      errno = EPERM;   	  	
      OSI_UTILITIES_EXIT(FAILURE);
   }

   /*Supplementary groups of the process should be removed. Otherwise, the process is by default a memeber 
     of "root" group, so can access all the files created by root user(if file's group permissions are set).*/
   if ( setgroups( 0, (const gid_t*) 0 ) < 0 )
   {
      OSI_UTILITIES_ERROR(("setgroups(clear supplementary groups) failed. errno = %d",errno));
      if(errno != ENOMEM) {
         errno = EPERM;	  
	  }
      OSI_UTILITIES_EXIT(FAILURE);
   }
   else
   {
      OSI_UTILITIES_INFO(("setgroups(clear supplementary groups) is success."));
   }
   
#if defined (_STORAGE_UTILITIES_DEBUG)
   /*verfiy user and group IDs before modified.*/
   priv_get_user_and_group_id(); 
#endif  

   /*set process real and effective group ID*/
#ifdef UTILS_USE_LIBC_SETUID
/*
	This code is kept under the macro just in case the older method is required for some projects (may be Evolution) for the safer side.
	This macro will not be enabled by default.
*/
   ret = setresgid(gid,gid,gid);
#else
   ret = priv_setresgid(gid);
#endif
   
   if(ret == 0)
   {
      OSI_UTILITIES_INFO(("setregid is success."));
   }
   else
   {
      OSI_UTILITIES_ERROR(("setregid failed. errno = %d",errno));
      errno = EPERM;	  
      OSI_UTILITIES_EXIT(FAILURE);
   }   

#if defined (_STORAGE_UTILITIES_DEBUG)
   /*verfiy user and group IDs after modification.*/
   priv_get_user_and_group_id();
#endif  

   OSI_UTILITIES_EXIT(SUCCESS);
}

/*set the user id by calling system.setreuid instead of libc setreuid*/
static inline int priv_setresuid(uid_t newuid)
{
	return syscall(SYS_setresuid,newuid,newuid,newuid);
}

/*set the group id by calling system.setregid instead of libc setregid*/
static inline int priv_setresgid(uid_t newgid)
{
	return syscall(SYS_setresgid,newgid,newgid,newgid);
}

/********************************************************************************/
/*** P U B L I C  I N T E R F A C E ****************************************/
/********************************************************************************/
/**
 ******************************************************************************
 * @brief This function will execute the switch of user context.
 *  This function will execute the switch of user context. 
 * The function should permanently alter the user context, while not relinquishing any user 
 * permissions at this stage. The function should set the effective group ID of the process to the
 * group requested.
 * Note - It is absolutely essential that the process cannot switch context back to the superuser
 * by any means after this call completes. Some OSs use the concept of saved user and group
 * IDs which can  be recalled, and which render all the work within this package useless. 
 * See the Linux Implementation Notes for further details.
 *
 * @param[in] user_name - set the process to the this user
 * @param[in] group_name - set the process to the this group
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t xprivs_switch_user(const char * const user_name,const char *  const group_name)
{
   int ret;
   
   OSI_UTILITIES_ENTER();
   display_baseline_version();

   /*Validate Input*/
   if (user_name == NULL && group_name == NULL)
   {
      OSI_UTILITIES_ERROR( ("NULL value passed as argument. "));
      OSI_UTILITIES_ASSERT();	  
      OSI_UTILITIES_EXIT(FAILURE);
   }
   
   if(group_name != NULL)
   {
      ret = priv_setgid(group_name);
      if(ret<0)
      {
         OSI_UTILITIES_ERROR( ("Set group id failed. "));
         OSI_UTILITIES_EXIT(FAILURE);		
      }
      else
      {
         OSI_UTILITIES_INFO( ("Set group id is success. "));	  		
      }
   }   
   if(user_name != NULL)
   {
      ret = priv_setuid(user_name);
      if(ret<0)
      {
         OSI_UTILITIES_ERROR( ("Set user id is failed. "));
         OSI_UTILITIES_EXIT(FAILURE);		
      }
      else
      {
         OSI_UTILITIES_INFO( ("Set user id is success. "));	  	
      }
   }
   OSI_UTILITIES_EXIT(SUCCESS);	  	   
}


/**
 ******************************************************************************
 * @brief .This function will permanently discard any privileges not required by the process.
 *  This function will permanently discard any privileges not required by the process. The privileges
 *  will be specified as a bitwise-or of the values.
 *  Note - It is absolutely essential that the process cannot regain discarded privileges by any
 *  means after this call completes. 
 *
 * @param[in] required_privs - privileges  required by the process.
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t xprivs_set_privileges(const uint32_t required_privs)
{
   int ret;
   struct __user_cap_header_struct header = { 0};
   struct __user_cap_data_struct data = {0};
   cap_user_header_t hdrp = &header;
   cap_user_data_t datap = &data;
   uint32_t add_privs = 0;

   OSI_UTILITIES_ENTER();

   OSI_UTILITIES_INFO(("Input capabilities from client = %d.",required_privs));

   hdrp->version = _LINUX_CAPABILITY_VERSION; /*TODO:  kernels 2.6.25+ prefer 64-bit  capabilities. 
                                                Need to add support for 4-bit capabilities.*/
    hdrp->pid = (pid_t) getpid();

#if defined (_STORAGE_UTILITIES_DEBUG)
   /*Get the process current capabilities*/
   ret = capget(hdrp,  datap);
   if(ret<0)
   {
      OSI_UTILITIES_ERROR(("capget() returned with error = %d",errno));
   }
   else
   {
      OSI_UTILITIES_INFO(("capget() retrun success.effective = 0x%x permitted = 0x%x inheritable = 0x%x", \
              datap->effective,datap->permitted,datap->inheritable));
   }
#endif

   if((required_privs & (uint32_t) XPRIV_CAP_NETWORK) == XPRIV_CAP_NETWORK){
      add_privs |= (uint32_t) PRIVILEGE_NETWORK; 
   }
   if((required_privs & (uint32_t) XPRIV_CAP_DISK) == XPRIV_CAP_DISK){
      add_privs |= (uint32_t) PRIVILEGE_DISK; 
   }
   if((required_privs & (uint32_t) XPRIV_CAP_TIME) == XPRIV_CAP_TIME){
      add_privs |= (uint32_t) PRIVILEGE_TIME; 
   }
   if((required_privs & (uint32_t) XPRIV_CAP_SCHEDULING) == XPRIV_CAP_SCHEDULING){
      add_privs |= (uint32_t) PRIVILEGE_SCHEDULING; 
   }
   if((required_privs & (uint32_t) XPRIV_CAP_USB) == XPRIV_CAP_USB){
      add_privs |= (uint32_t) PRIVILEGE_USB; 
   }
#ifdef XPRIV_CAP_POWER
   if((required_privs & (uint32_t) XPRIV_CAP_POWER) == XPRIV_CAP_POWER){
      add_privs |= (uint32_t) PRIVILEGE_POWER; 
   }
#endif
   /* It is absolutely essential that the process cannot regain discarded privileges by any 
      means after this function completes. So we set all privileges to the requested.*/
   /* WP368 4.4.1 Linux Implementation Notes
      when dropping privileges (using capset()), care must be taken to remove un-requested
      privileges from the permitted set, as well as the effective set. */
   datap->permitted = datap->effective = datap->inheritable = add_privs;
   OSI_UTILITIES_INFO(("User is trying to set (0x%x) capabilities.",add_privs));
	  
   /*set capabilities of process*/
   ret = capset(hdrp,  datap);
   if(ret<0)
   {
      OSI_UTILITIES_ERROR(("capset() returned with error = %d",errno));
      errno = EPERM;	  
      OSI_UTILITIES_EXIT(FAILURE);
   }
   else
   {
      OSI_UTILITIES_INFO(("capset() retrun success. \n"));
   }

#if defined (_STORAGE_UTILITIES_DEBUG)
   /*Get the process current capabilities*/
   ret = capget(hdrp,  datap);
   if(ret<0)
   {
      OSI_UTILITIES_ERROR(("capget() returned with error = %d",errno));
   }
   else
   {
      OSI_UTILITIES_INFO(("capget() retrun success.effective = 0x%x permitted = 0x%x inheritable = 0x%x", \
      datap->effective,datap->permitted,datap->inheritable));
   }
#endif

   OSI_UTILITIES_EXIT(SUCCESS);
}

/**
 ******************************************************************************
 * @brief This function will permanently discard any privileges not required by the process.
 * This function will retrieve the current privilege set for the calling thread/process. The privileges 
 * will be specified as a bitwise-or of the values from spec section 4.1.4.
 * Note - This value should be queried from the OS, and not cached from any calls to xprivs_set_privileges. 
 *
 * @param[out] current_privs -  current privilege set for the calling process.
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t xprivs_get_privileges( uint32_t * const current_privs)
{
   int ret;
   struct __user_cap_header_struct header = { 0};
   struct __user_cap_data_struct data = {0};
   cap_user_header_t hdrp = &header;
   cap_user_data_t datap = &data;
   uint32_t add_privs = 0;

		 
   OSI_UTILITIES_ENTER();

   if (current_privs == NULL)
   {
      OSI_UTILITIES_ERROR(("NULL value (current_privs) passed as argument."));	  
      OSI_UTILITIES_ASSERT(); 
      OSI_UTILITIES_EXIT(FAILURE);
   }
   
   hdrp->version = _LINUX_CAPABILITY_VERSION;/*TODO:  kernels 2.6.25+ prefer 64-bit  capabilities.
                                               Need to add support for 64-bit capabilities.*/
    hdrp->pid = (pid_t) getpid();

   *current_privs = 0;

   /*Get the process current capabilities*/
   ret = capget(hdrp,  datap);
   if(ret<0)
   {
      OSI_UTILITIES_ERROR(("capget() returned with error = %d",errno));
      errno = EPERM;	  
      OSI_UTILITIES_EXIT(FAILURE);
   }
   else
   {
      OSI_UTILITIES_INFO(("capget() retrun success.effective = 0x%x permitted = 0x%x inheritable = 0x%x", \
             datap->effective,datap->permitted,datap->inheritable));
			 
      if((datap->permitted & PRIVILEGE_NETWORK) == PRIVILEGE_NETWORK) {
         add_privs |= (uint32_t)(XPRIV_CAP_NETWORK); 
	  }
      if((datap->permitted & PRIVILEGE_DISK) == PRIVILEGE_DISK) {
         add_privs |= (uint32_t) (XPRIV_CAP_DISK);
	  }
      if((datap->permitted & PRIVILEGE_TIME) == PRIVILEGE_TIME) {
         add_privs |= (uint32_t) (XPRIV_CAP_TIME);
	  }
      if((datap->permitted & PRIVILEGE_SCHEDULING) == PRIVILEGE_SCHEDULING) {
         add_privs |= (uint32_t)(XPRIV_CAP_SCHEDULING);     
	  }
      if((datap->permitted & PRIVILEGE_USB) == PRIVILEGE_USB) {
         add_privs |= (uint32_t)(XPRIV_CAP_USB);
	  }
      *current_privs = add_privs;

      OSI_UTILITIES_INFO(("Process capabilities returned to client: %d",add_privs));
      OSI_UTILITIES_EXIT(SUCCESS);
   }
}

#endif
#endif
