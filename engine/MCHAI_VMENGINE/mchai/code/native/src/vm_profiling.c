/*
(c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

  The contents of this software are proprietary and confidential to
  the Hewlett-Packard Company. Use of this information is to be in
  accordance with the terms of the license agreement you entered
  into with Hewlett-Packard. Individuals having access to this
  software are responsible for maintaining the confidentiality of
  the content and for keeping the software secure when not in use.
  Transfer to any party is strictly forbidden other than as expressly
  permitted in writing by Hewlett-Packard Company.  Unauthorized
  transfer to or possession by any unauthorized party may be a
  criminal offense.

    HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED,
    INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
    SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT
    OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.

      HEWLETT-PACKARD COMPANY
      3000 Hanover St.
      Palo Alto, CA  94304
*/

/* PROFILING RELATED FUNCTIONS --- START */

#include "vm_defs.h"
#include "mchai.h"
#include "vm_profiling.h"

#include "nat.h"
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "nds_comm.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "com_nds.h"
#include "applog.h"
#include "startup.h"
#include "api_dvci.h"

#if defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)	
	extern char *str_array;
	extern char global_prof_name[256];
#endif

#ifdef FEATURE_VM_NATIVE_PROFILING
	extern NativeCallProfiling native_call_profiling[NATVFN_COUNT + 1];
#if defined(NATIVE_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	extern _Native_method_stack native_method_stack[100000];
	extern u32 native_method_stack_index;
	extern u32 total_native_call_count;
#endif
#endif

#ifdef FEATURE_VM_JAVA_PROFILING
	extern JavaCallProfiling java_call_profiling[JAVA_CALL_PROFILING_MAX_INDEX];
	extern jboolean f_enable_java_profiling;
	extern u16 new_java_call_index;
	extern u16 java_call_base_index;
#if defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	extern _Java_method_stack Java_method_stack[JAVA_METHOD_STACK_MAX_INDEX];
	extern u32 java_method_stack_index;
	extern u32 max_frame_depth;
#endif
#endif

#ifdef FEATURE_VM_OBJECT_PROFILING
	extern jboolean event_mchai_object_profiling;
	extern mchaiObjectData mchaiObjData[65534];
#endif

#ifdef JAVA_CALL_STACK_ON_DEMAND
	extern int max_index;
	extern int next_free;
	extern _Java_Call_Stack Java_Call_Stack[JAVA_CALL_STACK_MAX];
#ifdef OBJECT_JAVA_CALL_STACK
	extern jboolean object_file_present;
	extern int num_objects_in_object_file;
	extern char object_array[MAX_OBJECTS_IN_OBJECT_FILE][50];
#endif
#endif


#ifdef FEATURE_VM_NATIVE_PROFILING
/* Enables/Disables the VM engine native calls profiling */
void EnableNativeCallProfiling(u8 enable)
{
    if(enable)
    {
        f_enable_native_profiling = TRUE;
#ifdef NATIVE_PROFILER_XML
		EnableJavaCallProfiling(TRUE);
#endif /* NATIVE_PROFILER_XML */	
    }
    else
    {
#ifdef NATIVE_PROFILER_XML
		EnableJavaCallProfiling(FALSE);
#endif /* NATIVE_PROFILER_XML */   
		f_enable_native_profiling = FALSE;
    }
}

/* Dumps the data of Engine native calls profiling */
void PrintNativeProfilingData(void)
{	
    u16 idx                 = 0;
    u32 total_native_calls  = 0;
    u32 total_time          = 0;

    PDdbg_msg("FEATURE_VM_NATIVE_PROFILING: print data START\n");
    for(idx = 0; idx < NATVFN_COUNT;idx++)
    {
       if(NATIVE_PROFILING_DATA(idx).native_count != 0 && NATIVE_PROFILING_DATA(idx).total_time != 0 )
       {
            PDdbg_msg("\t NativeFunctionCount = %05lu :: TotalTime = %04lu :: MaxTime = %04lu :: MinTime = %04lu &",
                NATIVE_PROFILING_DATA(idx).native_count,NATIVE_PROFILING_DATA(idx).total_time,
                NATIVE_PROFILING_DATA(idx).max_time,NATIVE_PROFILING_DATA(idx).min_time);

            PDdbg_msg("\t FunctionName = (%s)\n",getNativeFunctionName(idx));
    }
       total_native_calls += NATIVE_PROFILING_DATA(idx).native_count;
       total_time += NATIVE_PROFILING_DATA(idx).total_time;
    }
    PDdbg_msg("\n\t Total number of native calls = [%lu] Total time taken = [%lu] ms\n",total_native_calls,total_time);
    PDdbg_msg("FEATURE_VM_NATIVE_PROFILING: print data END \n\n");
#ifdef NATIVE_PROFILER_XML
	print_native_java_method_stack();
#endif /* NATIVE_PROFILER_XML */
}

/* Clears the data of Engine native calls profiling */
void ClearNativeProfilingData(void)
{
    u32 idx                 = 0;
    f_enable_native_profiling = FALSE;
	
    for(idx = 0; idx < NATVFN_COUNT;idx++)
    {
       NATIVE_PROFILING_DATA(idx).native_count = 0;
       NATIVE_PROFILING_DATA(idx).total_time = 0;
       NATIVE_PROFILING_DATA(idx).min_time = 0;
       NATIVE_PROFILING_DATA(idx).max_time = 0;
    }
#ifdef NATIVE_PROFILER_XML
	for(idx=0;idx<100000;idx++)
	{
		native_method_stack[idx].java_method_stack_index = 0;
		native_method_stack[idx].native_index			 = 0xFFFF;
		native_method_stack[idx].time_taken				 = 0;
		native_method_stack[idx].processed				 = FALSE;
	}
	native_method_stack_index = 1;
	total_native_call_count = 0;
	ClearJavaCallStack();
#endif /* NATIVE_PROFILER_XML */
}
#endif /* FEATURE_VM_NATIVE_PROFILING */

#ifdef FEATURE_VM_JAVA_PROFILING
/* Enables/Disables the VM engine Java calls profiling */
void EnableJavaCallProfiling(u8 enable)
{
    if(enable)
    {
        f_enable_java_profiling = TRUE;
    }
    else
    {
    	f_enable_java_profiling = FALSE;
    }
}

/* Dumps the data of Engine native calls profiling */
void PrintJavaProfilingData(void)
{
    u32 idx                 = 0;
    u32 total_java_calls  = 0;
    u32 total_time          = 0;

    PDdbg_msg("FEATURE_VM_JAVA_PROFILING: print data START\n\n");
    for(idx = 0; idx < JAVA_CALL_PROFILING_MAX_INDEX;idx++)
    {
       if(JAVA_PROFILING_DATA(idx).java_count != 0 && JAVA_PROFILING_DATA(idx).total_time != 0 )
       {				
			PDdbg_msg("\t Count:%05lu :: T:%04lu ms (Max:%04lu) :: F:%-35s :: C:%s",JAVA_PROFILING_DATA(idx).java_count,
			JAVA_PROFILING_DATA(idx).total_time, JAVA_PROFILING_DATA(idx).max_time,
			get_tree_node_by_hash(g_mchai_gp->fdg.fld_meth_tree,JAVA_PROFILING_DATA(idx).methp->name_hash),
			get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,JAVA_PROFILING_DATA(idx).methp->owner_cls_hash));
       }
       total_java_calls += JAVA_PROFILING_DATA(idx).java_count;
       total_time += JAVA_PROFILING_DATA(idx).total_time;
    }
    PDdbg_msg("\n\t Total number of java calls = [%lu] Total time taken = [%lu]ms\n\n",total_java_calls,total_time);
    PDdbg_msg("FEATURE_VM_JAVA_PROFILING: print data END\n\n");
#ifdef JAVA_PROFILER_XML
	print_java_method_stack();
#endif
}

/* Clears the data of Engine java calls profiling */
void ClearJavaProfilingData(void)
{
    u32 i;

	for(i=0;i<MCP_MAX_FRAMES;i++)
	{
		g_mchai_gp->ready_queue->frame_stack[i].redundant_time			= 0;
		g_mchai_gp->ready_queue->frame_stack[i].native_time				= 0;
		g_mchai_gp->ready_queue->frame_stack[i].prev_time_java			= 0;
#ifdef JAVA_PROFILER_XML
		g_mchai_gp->ready_queue->frame_stack[i].java_method_stack_index	= 0;
#endif
	}

	for(i = 0; i < JAVA_CALL_PROFILING_MAX_INDEX;i++)
    {
       JAVA_PROFILING_DATA(i).java_count  	= 0;
       JAVA_PROFILING_DATA(i).total_time	= 0;
       JAVA_PROFILING_DATA(i).max_time 		= 0;
	   JAVA_PROFILING_DATA(i).link_num 		= 0;
	   JAVA_PROFILING_DATA(i).methp 		= NULL;
    }	
	new_java_call_index 	= 1;
	java_call_base_index 	= 65535;

#ifdef JAVA_PROFILER_XML
	ClearJavaCallStack();
#endif
}

#ifdef JAVA_PROFILER_XML
void ClearJavaCallStack(void)
{
	int i;
	for(i=0;i<JAVA_METHOD_STACK_MAX_INDEX;i++)
	{
		Java_method_stack[i].methp 			= NULL;
		Java_method_stack[i].diff_time 		= 0xDEADBEEF;
		Java_method_stack[i].pair_index 	= 0;
		Java_method_stack[i].caller_index 	= 0;
	}
	java_method_stack_index = 1;
	max_frame_depth 		= 1;
}	
#endif /* JAVA_PROFILER_XML */
#endif /* FEATURE_VM_JAVA_PROFILING */

/* this API will be invioked by engine to check if java object profiling is supported */
jboolean Mchai_is_object_profiling_supported(void) 
{
#ifdef FEATURE_VM_OBJECT_PROFILING
    return MC_TRUE;
#else
    return MC_FALSE;
#endif
}


/* This API enables the event based MCHAI Object profiling */
void enable_event_mchai_object_profiling(void)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	event_mchai_object_profiling = TRUE;
#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	EnableJavaCallProfiling(TRUE);
#endif
#else
	PDdbg_msg("enable_event_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}

/* This API disables the event based MCHAI Object profiling */
void disable_event_mchai_object_profiling(void)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	collect_garbage(g_mchai_gp);
	event_mchai_object_profiling = FALSE;
#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	EnableJavaCallProfiling(FALSE);
#endif	
#else
	PDdbg_msg("disable_event_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}

/* This API prints the event based MCHAI Object profiling data in form of views*/
void print_event_mchai_object_profiling(void)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	print_mchai_object_profiling(FALSE);
#if defined(OBJECT_PROFILER_XML)
	print_object_java_method_stack(FALSE);
#endif
#else
	PDdbg_msg("print_event_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}

void print_event_mchai_object_profilingAll(void)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	print_mchai_object_profiling(1);
#if defined(OBJECT_PROFILER_XML)
	print_object_java_method_stack(1);
#endif
#else
	PDdbg_msg("print_event_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}
/* This API clears the event based MCHAI Object profiling data */
void clear_event_mchai_object_profiling(void)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	int i;
	for(i=0;i<65534;i++)
	{
		mchaiObjData[i].event_valid = FALSE;
	}
#if defined(OBJECT_PROFILER_XML)
	ClearJavaCallStack();
#endif
#else
	PDdbg_msg("clear_event_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}

/* This API clears the global structure used for Mchai object profiling */
void clear_mchai_object_profiling(void)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	int i;
	for(i=0;i<65534;i++)
	{
		mchaiObjData[i].valid			= FALSE;
		mchaiObjData[i].event_valid 	= FALSE;
		mchaiObjData[i].processed		= FALSE;
		mchaiObjData[i].obj				= 0;
		mchaiObjData[i].size			= 0;
		mchaiObjData[i].methp			= NULL;
#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
		mchaiObjData[i].java_stack_index = 0;
#endif
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
		mchaiObjData[i].mchai_java_call_stack_id = 0;
#endif

	}
#else
	PDdbg_msg("clear_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}

/* This API prints the mchai Object profiling data in form of views */
void print_mchai_object_profiling(jboolean print_all)
{
#ifdef FEATURE_VM_OBJECT_PROFILING
	int i, j, obj_count=0,total_obj_count=0;
	unsigned long int obj_size=0,total_obj_size=0;

	ClassID clsid;
	FDMethod* methp;

	collect_garbage(g_mchai_gp);

	/* VIEW-1: This gives the Object-Number relation. i.e. how many times same type of object is created (& is alive) with the corresponding size */
	
	PDdbg_msg("--------------------------------------------------- VIEW-1 :: OBJECT-NUMBER Relation :: START----------------------------------------------\n");
	PDdbg_msg("-------------------------------------------------------------------------------------------------------------------------------------------\n");
	PDdbg_msg("|                                                  Object                                                        | Number |  Size(bytes)  |\n");
	PDdbg_msg("-------------------------------------------------------------------------------------------------------------------------------------------\n");	
	for(i=0;i<65534;i++)
	{
		if(((print_all == TRUE && mchaiObjData[i].valid == TRUE) || (print_all == FALSE && mchaiObjData[i].event_valid == TRUE)) && mchaiObjData[i].processed == FALSE)
		{
			clsid = GET_OBJTYPE(mchaiObjData[i].obj);
			obj_count ++;
			obj_size += mchaiObjData[i].size;
			for(j=i+1;j<65534;j++)
			{
				if(((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE)) && clsid == GET_OBJTYPE(mchaiObjData[j].obj))
				{
					mchaiObjData[j].processed = TRUE;
					obj_count ++;
					obj_size += mchaiObjData[j].size;
				}
			}
			PDdbg_msg("| %110s | %4d   | %13lu |\n",get_cls_name(g_mchai_gp,clsid),obj_count,obj_size);
			total_obj_count += obj_count;
			total_obj_size += obj_size;
			obj_count = 0;
			obj_size = 0;
		}			
	}
	PDdbg_msg("Total Object Count : %d\n",total_obj_count);
	PDdbg_msg("Total Size : %lu\n",total_obj_size);
	total_obj_count = 0;
	total_obj_size = 0;
	for(i=0;i<65534;i++)
	{
		mchaiObjData[i].processed = FALSE;
	}
	PDdbg_msg("-------------------------------------------------- VIEW-1 :: OBJECT-NUMBER Relation :: END-------------------------------------------------\n");


	/* VIEW-2: This gives the Object-Created Class/Method relation. It prints the method and class which has created the object using 'new' along with the corresponding size */
	
	PDdbg_msg("------------------------------------------------------------------------------------------------------------------------- VIEW-2 :: OBJECT-METHOD Relation :: START-------------------------------------------------------------------------------------------------------------------------------------\n");
	PDdbg_msg("--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------\n");
	PDdbg_msg("|												   Object														  | 											   Created Class													 |				   Method				  | Number |  Size(bytes)  |\n");	
	PDdbg_msg("--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------\n");

#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
	int dummy_count;
#endif
	for(i=0;i<65534;i++)
	{
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
		dummy_count = 1;
#endif
		if(((print_all == TRUE && mchaiObjData[i].valid == TRUE) || (print_all == FALSE && mchaiObjData[i].event_valid == TRUE)) && mchaiObjData[i].processed == FALSE)
		{
			clsid = GET_OBJTYPE(mchaiObjData[i].obj);
			methp = mchaiObjData[i].methp;
			obj_count ++;
			obj_size += mchaiObjData[i].size;
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)		
			PDdbg_msg("<CALL_STACK>\n");
#endif			
			for(j=i+1;j<65534;j++)
			{
				if(((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE)) && clsid == GET_OBJTYPE(mchaiObjData[j].obj) && methp == mchaiObjData[j].methp)
				{
					mchaiObjData[j].processed = TRUE;
					obj_count ++;
					obj_size += mchaiObjData[j].size;
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
					if(mchaiObjData[j].mchai_java_call_stack_id != 0)
					{
						PDdbg_msg("<Count_%d>\n",dummy_count);
						print_app_call_stack(mchaiObjData[j].mchai_java_call_stack_id, NULL);
						PDdbg_msg("</Count_%d>\n",dummy_count);
						dummy_count++;
					}
					else
					{
						if(dummy_count == 1)
						{
							PDdbg_msg("Sorry, You have not requested for the call stack of this object!!\nTo obtain the call stack for this object, put the complete name of this object inside Objectfile.txt inside bin folder\n");
							dummy_count++;
						}
					}
#endif
				}
			}
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
			if(obj_count == 1)
			{
				if(mchaiObjData[i].mchai_java_call_stack_id != 0)
				{
					PDdbg_msg("<Count_%d>\n",dummy_count);
					print_app_call_stack(mchaiObjData[i].mchai_java_call_stack_id, NULL);
					PDdbg_msg("</Count_%d>\n",dummy_count);
					dummy_count++;
				}
				else
				{
					PDdbg_msg("Sorry, You have not requested for the call stack of this object!!\nTo obtain the call stack for this object, put the complete name of this object inside Objectfile.txt inside bin folder\n");
				}
			}
			PDdbg_msg("</CALL_STACK>\n");
#endif			
			if(methp != NULL)
				PDdbg_msg("| %110s | %110s | %40s | %4d   | %13lu |\n",get_cls_name(g_mchai_gp,clsid), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,methp->owner_cls_hash), get_method_name_xml_specific(methp), obj_count, obj_size);
			else
				PDdbg_msg("| %110s | %110s | %40s | %4d   | %13lu |\n",get_cls_name(g_mchai_gp,clsid), "NATIVE/Unknown", "NATIVE Method/Unknown",obj_count, obj_size);
			total_obj_count += obj_count; 
			total_obj_size += obj_size;
			obj_count = 0;
			obj_size = 0;
		}			
	}
	PDdbg_msg("Total Object Count : %d\n",total_obj_count);
	PDdbg_msg("Total Size : %lu\n",total_obj_size);
	total_obj_count = 0;
	total_obj_size = 0;
	for(i=0;i<65534;i++)
	{
		mchaiObjData[i].processed = FALSE;
	}
	PDdbg_msg("------------------------------------------------------------------------------------------------------------------------ VIEW-2 :: OBJECT-METHOD Relation :: END----------------------------------------------------------------------------------------------------------------------------------------\n");


	/* VIEW-3: This gives the Class-No. of obj relation. This is a class centric data which says the number of objects created by a particular object using 'new' along with corresponding size */
	
	PDdbg_msg("------------------------------------------------ VIEW-3 :: CLASS-NUMBER_OF_OBJ Relation :: START------------------------------------------\n");
	PDdbg_msg("------------------------------------------------------------------------------------------------------------------------------------------\n");
	PDdbg_msg("|												   Class														 | Number |  Size(bytes)  |\n");
	PDdbg_msg("------------------------------------------------------------------------------------------------------------------------------------------\n");
	for(i=0;i<65534;i++)
	{
		if(((print_all == TRUE && mchaiObjData[i].valid == TRUE) || (print_all == FALSE && mchaiObjData[i].event_valid == TRUE)) && mchaiObjData[i].processed == FALSE)
		{
			methp = mchaiObjData[i].methp;
			if(methp != NULL)
			{
				obj_count ++;
				obj_size += mchaiObjData[i].size;
				for(j=i+1;j<65534;j++)
				{
					if(((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE)) && methp->owner_cls_hash == (mchaiObjData[j].methp)->owner_cls_hash)
					{
						mchaiObjData[j].processed = TRUE;
						obj_count ++;
						obj_size += mchaiObjData[j].size;
					}
				}
				PDdbg_msg("| %110s | %4d   | %13lu |\n",get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree, methp->owner_cls_hash), obj_count, obj_size);
				total_obj_count += obj_count;
				total_obj_size += obj_size;
				obj_count = 0;
				obj_size = 0;
			}
		}			
	}
	PDdbg_msg("Total Object Count : %d\n",total_obj_count);
	PDdbg_msg("Total Size : %lu\n",total_obj_size);
	total_obj_count = 0;
	total_obj_size = 0;
	for(i=0;i<65534;i++)
	{
		mchaiObjData[i].processed = FALSE;
	}
	PDdbg_msg("------------------------------------------------ VIEW-3 :: CLASS-NUMBER_OF_OBJ Relation :: END-------------------------------------------\n");	

#if 0
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
	if(object_file_present == TRUE)
	{
		int count = 1;
		PDdbg_msg("------------------------------------------------ VIEW-4 :: JAVA Call Stack :: START-------------------------------------------\n");
		for(i=0;i<num_objects_in_object_file;i++)
		{
			PDdbg_msg("-------------------------------------- Object : %s --------------------------------------\n",object_array[i]);
			for(j=0;j<65534;j++)
			{
				if((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE))
				{
					if( strcmp(get_cls_name(g_mchai_gp,GET_OBJTYPE(mchaiObjData[j].obj)),object_array[i]) == 0 )
					{
						PDdbg_msg("------ Count : %d------\n",count);
						print_app_call_stack(mchaiObjData[j].mchai_java_call_stack_id, NULL);
						count++; 
					}
				}
			}
			count = 1;
			PDdbg_msg("-----------------------------------------------------------------------------------------\n");
		}
		PDdbg_msg("------------------------------------------------ VIEW-4 :: JAVA Call Stack :: END-------------------------------------------\n");
	}
#endif
#endif

#else
	PDdbg_msg("print_mchai_object_profiling - FEATURE_VM_OBJECT_PROFILING not supported !!!!!\n");
#endif
}


unsigned long int get_mchai_object_profiling_total_size()
{
	unsigned long int total_obj_size=0;
#ifdef FEATURE_VM_OBJECT_PROFILING
	jboolean print_all = FALSE;
	int i, j, obj_count=0,total_obj_count=0;
	unsigned long int obj_size=0;

	ClassID clsid;
	FDMethod* methp;

	collect_garbage(g_mchai_gp);

	for(i=0;i<65534;i++)
	{
		if(((print_all == TRUE && mchaiObjData[i].valid == TRUE) || (print_all == FALSE && mchaiObjData[i].event_valid == TRUE)) && mchaiObjData[i].processed == FALSE)
		{
			clsid = GET_OBJTYPE(mchaiObjData[i].obj);
			obj_count ++;
			obj_size += mchaiObjData[i].size;
			for(j=i+1;j<65534;j++)
			{
				if(((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE)) && clsid == GET_OBJTYPE(mchaiObjData[j].obj))
				{
					mchaiObjData[j].processed = TRUE;
					obj_count ++;
					obj_size += mchaiObjData[j].size;
				}
			}
			total_obj_count += obj_count;
			total_obj_size += obj_size;
			obj_count = 0;
			obj_size = 0;
		}
	}

#endif
return total_obj_size;
}



#if defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)
#if defined (NAME_TREES)
char* get_method_name_xml_specific(FDMethod* methp)
{
	char* prof_name = global_prof_name;
	str_array = (char *)get_tree_node_by_hash(g_mchai_gp->fdg.fld_meth_tree,methp->name_hash);

	if(strcmp(str_array,"<init>") == 0)
	{
		strcpy(prof_name, "init");
	}
	else if(strcmp(str_array,"<clinit>") == 0)
	{
		strcpy(prof_name, "clinit");
	}
	else if(strchr(str_array, '$') != NULL)
	{
		strcpy(prof_name, str_array);
		strncpy(strchr(prof_name, '$'), "-", 1);
	}
	else if(strchr(str_array, ';') != NULL)
	{
		strcpy(prof_name, str_array);
		strncpy(strchr(prof_name, ';'), "-", 1);
	}
	else 
	{
		prof_name = str_array;
	}
	
	return prof_name;
}
#endif /* defined (NAME_TREES) */
#endif /* defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND) */

#if defined(FEATURE_VM_NATIVE_PROFILING) && defined(NATIVE_PROFILER_XML)
char* get_native_method_name_xml_specific(u16 idx)
{
	char *prof_name = global_prof_name;
	str_array = getNativeFunctionName(idx);

	strcpy(prof_name, str_array);

	if(strstr(prof_name,"<init>") != NULL)
	{
		strncpy(strstr(prof_name,"<init>"), " init ", 6);
	}
	else if(strstr(prof_name,"<clinit>") != NULL)
	{
		strncpy(strstr(prof_name,"<clinit>"), " clinit ", 8);
	}
	else if(strchr(prof_name, '$') != NULL)
	{
		strncpy(strchr(prof_name, '$'), "-", 1);
	}
	
	return prof_name;
}
#endif

#if defined(FEATURE_VM_JAVA_PROFILING) && defined(JAVA_PROFILER_XML)
void print_java_method_stack(void)
{
	FILE *fp = NULL;
	int i,j;
	int num = 1;
	char msg[500];
	PROFILING_TIME_DECLARATION(prev_time, curr_time, diff_time);
	
    PROFILING_GET_TIME(prev_time);
	
#ifdef CDI_IMPLEMENTATION
	static int count = 1;
	char file_name[50];

	sprintf(file_name, "%sjava_stack_%d.xml",XML_FILE_PATH,count);
	count ++;
	
	fp = fopen(file_name, "w");
	EPGE_RAW_DBG(("File opened\n"));
	
	if(fp == NULL)
	{
		EPGE_RAW_DBG(("ERROR!! Couldn't open the file to write\n"));
	}
	else
#endif
	{
		sprintf(msg, "<JAVA_METHOD_PROFILER>\n");
		PROFILING_FPRINTF(fp, msg);
		for(i=1;i<java_method_stack_index;i++)
		{
			if(Java_method_stack[i].diff_time == 0xDEADBEEF)
			{
			sprintf(msg, "<%-30s \t\t\tT=\"%3lu\"\t\t\tC=\"%s\"",get_method_name_xml_specific(Java_method_stack[i].methp), Java_method_stack[(Java_method_stack[i].pair_index)].diff_time, get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[i].methp->owner_cls_hash));
			PROFILING_FPRINTF(fp, msg);
			
#if defined(FEATURE_VM_OBJECT_PROFILING) && defined(JAVA_PROFILER_MASK)
				num = 1;
				for(j=0;j<65534;j++)
				{
					if((i==mchaiObjData[j].java_stack_index) && mchaiObjData[j].event_valid==TRUE)
					{
						sprintf(msg, "\t\t\tO%dO=\"%s\"",num,get_cls_name(g_mchai_gp,GET_OBJTYPE(mchaiObjData[j].obj)));
						PROFILING_FPRINTF(fp, msg);
						num++;
					}
				}						
#endif
				PROFILING_GET_TIME_DIFFERENCE(prev_time, curr_time, diff_time);

#if defined(FEATURE_VM_NATIVE_PROFILING) && defined(JAVA_PROFILER_MASK)
				num = 1;
				for(j=0;j<native_method_stack_index;j++)
				{
					if((i == native_method_stack[j].java_method_stack_index) && (native_method_stack[j].native_index != 0xFFFF))
					{
						sprintf(msg, "\t\t\tNat_%d_Nat=\"%s took %d ms\"",num, getNativeFunctionName(native_method_stack[j].native_index), native_method_stack[j].time_taken);
						PROFILING_FPRINTF(fp, msg);
						num++;
					}
				}
				PROFILING_GET_TIME_DIFFERENCE(prev_time, curr_time, diff_time);	
#endif
				sprintf(msg, ">\n");
				PROFILING_FPRINTF(fp, msg);
			}
			else
			{
				sprintf(msg, "</%s>\n",get_method_name_xml_specific(Java_method_stack[i].methp));
				PROFILING_FPRINTF(fp, msg);
			}
			
			if(diff_time >100000)
			{
				OSTimeDly(2);
				PROFILING_GET_TIME(prev_time);
			}	
		}
		sprintf(msg, "</JAVA_METHOD_PROFILER>\n");
		PROFILING_FPRINTF(fp, msg);
		fflush(fp);
		fclose(fp);
#ifdef CDI_IMPLEMENTATION		
		EPGE_RAW_DBG(("File closed\n"));
#endif
	}
}
#endif

#if defined(FEATURE_VM_NATIVE_PROFILING) && defined(NATIVE_PROFILER_XML)
void print_native_java_method_stack(void)
{
	FILE *fp = NULL;
	int i,j;
	int call_stack_count = 1, index_count=1;
	u32 total_time=0, total_calls = 0, total_time_consuming_calls = 0;
	u32 java_method_stack_index;
	u16 native_index;
	char msg[500];
	PROFILING_TIME_DECLARATION(prev_time, curr_time, diff_time);
	
	PROFILING_GET_TIME(prev_time);

#ifdef CDI_IMPLEMENTATION
	static int count = 1;
	char file_name[50];

	sprintf(file_name,"%snative_stack_%d.xml",XML_FILE_PATH,count);
	count ++;
	
	fp = fopen(file_name, "w");
	EPGE_RAW_DBG(("File opened\n"));
	
	if(fp == NULL)
	{
		EPGE_RAW_DBG(("ERROR!! Couldn't open the file to write\n"));
	}
	else
#endif
	{
		for(i=0;i<100000;i++)
		{
			native_method_stack[i].processed = FALSE;
		}

		for(i=0;i<native_method_stack_index;i++)
		{
			if(native_method_stack[i].native_index != 0xFFFF)
			{
				total_time += native_method_stack[i].time_taken;
			}
		}

		sprintf(msg, "<NATIVE_METHOD_PROFILER>\n");
		PROFILING_FPRINTF(fp, msg);

		sprintf(msg, "<SUMMARY SRC=\"%lu Native calls took %lu ms\"></SUMMARY>\n",total_native_call_count, total_time);
		PROFILING_FPRINTF(fp, msg);
		total_time = 0;
		
		for(i=0;i<native_method_stack_index;i++)
		{
			if((native_method_stack[i].native_index != 0xFFFF) && (native_method_stack[i].processed == FALSE))
			{
				native_index = native_method_stack[i].native_index;

				for(j=i;j<native_method_stack_index;j++)
				{
					if((native_method_stack[j].native_index != 0xFFFF) && (native_index == native_method_stack[j].native_index))
					{
						total_time += native_method_stack[j].time_taken;
						total_time_consuming_calls++;
					}
				}

				for(j=0;j<NATVFN_COUNT;j++)
				{
					if(j == native_index)
					{
						total_calls = NATIVE_PROFILING_DATA(j).native_count;
					}
				}

				sprintf(msg, "<NAT_FUNC SRC=\"%lu ms was consumed by %lu total calls (%lu time consuming calls) of %s\">\n",total_time, total_calls, total_time_consuming_calls, get_native_method_name_xml_specific(native_method_stack[i].native_index));
				PROFILING_FPRINTF(fp, msg);
				
				for(j=i;j<native_method_stack_index;j++)
				{
					if((native_method_stack[j].native_index != 0xFFFF) && (native_index == native_method_stack[j].native_index))
					{
						java_method_stack_index = native_method_stack[j].java_method_stack_index;
						sprintf(msg, "<CALL_STACK_%d Start=\"%lu ms :: %s in %s\">\n",call_stack_count, native_method_stack[j].time_taken, get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[java_method_stack_index].methp->owner_cls_hash));
						PROFILING_FPRINTF(fp, msg);

						do{
							sprintf(msg, "<%s C=\"Class : %s\"></%s>\n", get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[java_method_stack_index].methp->owner_cls_hash), get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp));
							PROFILING_FPRINTF(fp, msg);
							java_method_stack_index = Java_method_stack[java_method_stack_index].caller_index;
							index_count++;
							
						}while(Java_method_stack[java_method_stack_index].caller_index != 0);

						sprintf(msg, "<%s C=\"Class : %s\"></%s>\n", get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[java_method_stack_index].methp->owner_cls_hash), get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp));
						PROFILING_FPRINTF(fp, msg);
						
						native_method_stack[j].processed = TRUE;
						sprintf(msg, "</CALL_STACK_%d>\n",call_stack_count);
						PROFILING_FPRINTF(fp, msg);
						call_stack_count++;
						index_count = 1;
					}
							
				}

				PROFILING_GET_TIME_DIFFERENCE(prev_time, curr_time, diff_time);
				if(diff_time >100000)
				{
					OSTimeDly(2);
					PROFILING_GET_TIME(prev_time);
				}
				
				call_stack_count = 1;
				total_time = 0;
				total_time_consuming_calls = 0;
				total_calls = 0;

				sprintf(msg, "</NAT_FUNC>\n");
				PROFILING_FPRINTF(fp, msg);
						
			}
		}

		for(i=0;i<100000;i++)
		{
			native_method_stack[i].processed = FALSE;
		}

		sprintf(msg, "</NATIVE_METHOD_PROFILER>\n");
		PROFILING_FPRINTF(fp, msg);
		fflush(fp);
		fclose(fp);
#ifdef CDI_IMPLEMENTATION		
		EPGE_RAW_DBG(("File closed\n"));
#endif
	}
}
#endif /* FEATURE_VM_NATIVE_PROFILING && NATIVE_PROFILER_XML */

#if defined(FEATURE_VM_OBJECT_PROFILING) && defined(OBJECT_PROFILER_XML)
void print_object_java_method_stack(jboolean print_all)
{
	FILE *fp = NULL;
	int i,j;
	int call_stack_count = 1, index_count=1;
	u32 obj_size=0, obj_count=0;
	u32 java_method_stack_index;
	ClassID clsid;
	char msg[500];

#ifdef CDI_IMPLEMENTATION
	static int count = 1;
	char file_name[50];

	sprintf(file_name,"%sobject_stack_%d.xml",XML_FILE_PATH,count);
	count ++;

	fp = fopen(file_name, "w");	
	EPGE_RAW_DBG(("File opened\n"));
	
	if(fp == NULL)
	{
		EPGE_RAW_DBG(("ERROR!! Couldn't open the file to write\n"));
	}
	else
#endif	
	{
		for(i=0;i<65534;i++)
		{
			mchaiObjData[i].processed = FALSE;
		}

		for(i=0;i<65534;i++)
		{
			if(((print_all == TRUE && mchaiObjData[i].valid == TRUE) || (print_all == FALSE && mchaiObjData[i].event_valid == TRUE)))
			{
				obj_size +=  mchaiObjData[i].size;
				obj_count ++;
			}
		}

		sprintf(msg, "<MCHAI_OBJECT_PROFILER>\n");
		PROFILING_FPRINTF(fp, msg);

		sprintf(msg, "<HEAP_SUMMARY SRC=\"%d bytes FREE in Heap out of total %d bytes\"></HEAP_SUMMARY>\n",Java_com_nds_lang_Runtime_freeMemory(g_mchai_gp, 0), Java_com_nds_lang_Runtime_totalMemory(g_mchai_gp, 0));
		PROFILING_FPRINTF(fp, msg);
		sprintf(msg, "<OBJECT_SUMMARY SRC=\"%d Alive Objects consumed %d bytes\"></OBJECT_SUMMARY>\n",obj_count, obj_size);
		PROFILING_FPRINTF(fp, msg);

		for(i=0;i<65534;i++)
		{
			mchaiObjData[i].processed = FALSE;
		}
		obj_size = 0;
		obj_count = 0;

		for(i=0;i<65534;i++)
		{
			if(((print_all == TRUE && mchaiObjData[i].valid == TRUE) || (print_all == FALSE && mchaiObjData[i].event_valid == TRUE)) && mchaiObjData[i].processed == FALSE)
			{
				clsid = GET_OBJTYPE(mchaiObjData[i].obj);

				for(j=i;j<65534;j++)
				{
					if(((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE)) && clsid == GET_OBJTYPE(mchaiObjData[j].obj))
					{
						obj_size +=  mchaiObjData[j].size;
						obj_count++;
					}
				}

				sprintf(msg, "<Object SRC=\"%4d bytes consumed by %d objects of %s\">\n",obj_size, obj_count, get_cls_name(g_mchai_gp,clsid));
				PROFILING_FPRINTF(fp, msg);
				
				for(j=i;j<65534;j++)
				{
					if(((print_all == TRUE && mchaiObjData[j].valid == TRUE) || (print_all == FALSE && mchaiObjData[j].event_valid == TRUE)) && clsid == GET_OBJTYPE(mchaiObjData[j].obj))
					{
						java_method_stack_index = mchaiObjData[j].java_stack_index;
						sprintf(msg, "<CALL_STACK_%d Start=\"%d bytes :: %s in %s\">\n",call_stack_count, mchaiObjData[j].size, get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[java_method_stack_index].methp->owner_cls_hash));
						PROFILING_FPRINTF(fp, msg);

						do{
							sprintf(msg, "<%s C=\"Class : %s\"></%s>\n", get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[java_method_stack_index].methp->owner_cls_hash), get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp));
							PROFILING_FPRINTF(fp, msg);	
							java_method_stack_index = Java_method_stack[java_method_stack_index].caller_index;
							index_count++;
							
						}while(Java_method_stack[java_method_stack_index].caller_index != 0);
						    sprintf(msg, "<%s C=\"Class : %s\"></%s>\n", get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_method_stack[java_method_stack_index].methp->owner_cls_hash), get_method_name_xml_specific(Java_method_stack[java_method_stack_index].methp));
						    PROFILING_FPRINTF(fp, msg);	
						
						mchaiObjData[j].processed = TRUE;
						sprintf(msg, "</CALL_STACK_%d>\n",call_stack_count);
						PROFILING_FPRINTF(fp, msg);
						call_stack_count++;
						index_count = 1;
					}
				}
				call_stack_count = 1;
				obj_size = 0;
				obj_count = 0;

				sprintf(msg, "</Object>\n");
				PROFILING_FPRINTF(fp, msg);
						
			}
		}

		for(i=0;i<65534;i++)
		{
			mchaiObjData[i].processed = FALSE;
		}

		sprintf(msg, "</MCHAI_OBJECT_PROFILER>\n");
		PROFILING_FPRINTF(fp, msg);
		fflush(fp);
		fclose(fp);
#ifdef CDI_IMPLEMENTATION		
		EPGE_RAW_DBG(("File closed\n"));
#endif
	}
}
#endif /* FEATURE_VM_OBJECT_PROFILING && OBJECT_PROFILER_XML */

#ifdef JAVA_CALL_STACK_ON_DEMAND
u32 find_free_slot()
{
	u32 i;
	
	if(next_free != 0)
	{
		return next_free;
	}
	else
	{
		for(i=0; i<JAVA_CALL_STACK_MAX; i++)
		{
			if(Java_Call_Stack[i].free == TRUE)
			{
				return i;
			}
		}
		return next_free;
	}
}

u32 Store_app_call_stack()
{
	u32 index;
	i16 i;
	
	index = find_free_slot();
	if(max_index < JAVA_CALL_STACK_MAX-1)
	{
		next_free = ++ max_index;
	}
	else
	{
		next_free = 0;
	}
		/* ... Store everything in index ... */


	for(i=g_mchai_gp->ready_queue->top_frame;i>=0;i--)
	{
		Java_Call_Stack[index].methp_array[i] = g_mchai_gp->ready_queue->frame_stack[i].methp;
	}
	Java_Call_Stack[index].max_col = g_mchai_gp->ready_queue->top_frame;
	Java_Call_Stack[index].free = FALSE;
		
	return index;
}

void print_app_call_stack(u16 index, FILE *fp)
{
	i16 i;

	if(index == 0)
	{
		if(fp == NULL)
		{
			PDdbg_msg("Call Stack Not Available\n");
		}
		else
		{
			fprintf(fp, "Call Stack Not Available\n");
		}
	}
	else
	{
		for(i=Java_Call_Stack[index].max_col;i>=0;i--)
		{
			if(Java_Call_Stack[index].methp_array[i] != NULL)
			{ 
				if(fp == NULL)
				{
					PDdbg_msg("<%s C=\"Class : %s\"></%s>\n", get_method_name_xml_specific(Java_Call_Stack[index].methp_array[i]), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_Call_Stack[index].methp_array[i]->owner_cls_hash), get_method_name_xml_specific(Java_Call_Stack[index].methp_array[i]));
				}
				else
				{
					fprintf(fp, "<%s C=\"Class : %s\"></%s>\n", get_method_name_xml_specific(Java_Call_Stack[index].methp_array[i]), get_tree_node_by_hash(g_mchai_gp->fdg.cls_tree,Java_Call_Stack[index].methp_array[i]->owner_cls_hash), get_method_name_xml_specific(Java_Call_Stack[index].methp_array[i]));
				}				
			}
			else
			{
				if(fp == NULL)
				{
					PDdbg_msg("<Methp NULL> </Methp NULL>\n");
				}
				else
				{
					fprintf(fp, "<Methp NULL> </Methp NULL>\n");
				}
			}
		}
	}
}

void delete_app_call_index(int index)
{
	if(index > 0)
	{
		next_free = index;
		Java_Call_Stack[index].free = TRUE;
		if(max_index < JAVA_CALL_STACK_MAX-1)
		{
			max_index--;
		}
	}
}

void delete_app_call_stack(void)
{
	u16 i, j;
	for(i=0;i<JAVA_CALL_STACK_MAX;i++)
	{
		for(j=0;j<MCP_MAX_FRAMES;j++)
		{
			Java_Call_Stack[i].methp_array[j] = NULL;			
		}
		Java_Call_Stack[i].max_col = 0;
		Java_Call_Stack[i].free = TRUE;
	}
	
	max_index	= 0;
	next_free	= ++ max_index;
}

#ifdef OBJECT_JAVA_CALL_STACK
void read_obj_breakpoints_from_file(void)
{
    FILE *fp = NULL;
	int i;
	
    fp = fopen(MCHAI_JAVA_CALL_STACK_OBJECT_FILE,"r");
    if(fp!=NULL)
    {
    	object_file_present = TRUE;
		fscanf(fp,"%d",&num_objects_in_object_file);
		for(i=0;i<num_objects_in_object_file;i++)
		{
			fscanf(fp,"%s",object_array[i]);
		}
    }
}
#endif /* OBJECT_JAVA_CALL_STACK */
#endif /* JAVA_CALL_STACK_ON_DEMAND */

/* PROFILING RELATED FUNCTIONS --- END */


