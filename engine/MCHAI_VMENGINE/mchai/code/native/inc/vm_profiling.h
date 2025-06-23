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

/* PROFILING RELATED ---------------------------------------------------------------------------- START */


#ifndef __vm_profiling_h__
#define __vm_profiling_h__

extern jboolean start_java_profiling;
extern jboolean f_enable_native_profiling;

/* DEFINES ----------------------------------------------------------------- START*/

#ifdef FEATURE_VM_JAVA_PROFILING
	#define JAVA_CALL_PROFILING_MAX_INDEX 100000
#if defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	#define XML_FILE_PATH "/NDS/bin/"
	#define JAVA_METHOD_STACK_MAX_INDEX	500000
#endif /* defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */
#endif /* FEATURE_VM_JAVA_PROFILING */

#ifdef FEATURE_VM_NATIVE_PROFILING
	#define NATIVE_PROFILING_DATA(idx)      native_call_profiling[idx]
#endif /* #ifdef FEATURE_VM_NATIVE_PROFILING */

#ifdef JAVA_CALL_STACK_ON_DEMAND
	#define JAVA_CALL_STACK_MAX 10000
#ifdef OBJECT_JAVA_CALL_STACK
	#define MAX_OBJECTS_IN_OBJECT_FILE			10
	#define MCHAI_JAVA_CALL_STACK_OBJECT_FILE   "/NDS/bin/Objectfile.txt"
#endif /* OBJECT_JAVA_CALL_STACK */
#endif /* JAVA_CALL_STACK_ON_DEMAND */


/* MACROS */

/* COMMON */

/* AUTO_PROFILING to be used for debugging stress scenarios. 
Involves profiling CallVoidMethod and collect_garbage. 
Usage : Add as a project define in defines.mk if FEATURE_VM_NATIVE_PROFILING is used.
*/
/*
FEATURE_VM_JAVA_PROFILING profiles all the Java methods for the count and time taken in ms.
It is to be noted that the total time taken by a function is the time taken by the function alone excluding the time taken by the function it calls within.
i.e. If Function A calls B which in turn calls C, the total time for funtion B doesn't include the time taken by C and time taken by A does not inclue time taken by both B anc C.
*/
#if defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING)
	#define PROFILING_GET_TIME(get_time)     								APIGetTimeInMS(&get_time)
	#define PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time)     	u32 prev_time, curr_time, diff_time;\
																			prev_time = curr_time = diff_time = 0;
	#define PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time)	diff_time = curr_time - prev_time
	#ifdef AUTO_PROFILING
		#ifndef PROFILING_THRESHOLD
			#define PROFILING_THRESHOLD          		1000/* This is in ms */
		#endif /* PROFILING_THRESHOLD */

		#define PROFILING_AUTO_CALL_VOID_START			PROFILING_TIME_DECLARATION(prev_time, curr_time, diff_time);\
														PROFILING_AUTO_CALL_VOID_NATIVE_START;\
														PROFILING_AUTO_CALL_VOID_JAVA_START;\
													    PROFILING_GET_TIME(prev_time);
														
		#define PROFILING_AUTO_CALL_VOID_END			PROFILING_GET_TIME(curr_time);\
													    PROFILING_GET_TIME_DIFFERENCE(prev_time, curr_time, diff_time);\
														if(diff_time > PROFILING_THRESHOLD)\
													    {\
															PDdbg_msg("CallVoidMethod Taking %lu ms",diff_time);\
															PROFILING_AUTO_CALL_VOID_NATIVE_END;\
															PROFILING_AUTO_CALL_VOID_JAVA_END;\
													    }
		#define PROFILING_AUTO_GC_START					PROFILING_TIME_DECLARATION(prev_time, curr_time, diff_time);\
	    												PROFILING_GET_TIME(prev_time);
		
		#define PROFILING_AUTO_GC_END					PROFILING_GET_TIME(curr_time);\
													    PROFILING_GET_TIME_DIFFERENCE(prev_time, curr_time, diff_time);\
													    PDdbg_msg("Collect Garbage Time taken %lu ms",diff_time); 
	#else
		#define PROFILING_AUTO_CALL_VOID_START
		#define PROFILING_AUTO_CALL_VOID_END
		#define PROFILING_AUTO_GC_START					
		#define PROFILING_AUTO_GC_END
	#endif
#else
	#define PROFILING_GET_TIME(get_time)
	#define PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time)
	#define PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time)
	#define PROFILING_AUTO_CALL_VOID_START
	#define PROFILING_AUTO_CALL_VOID_END
	#define PROFILING_AUTO_GC_START					
	#define PROFILING_AUTO_GC_END
#endif /* defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) */

#if defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)	
	#ifdef CDI_IMPLEMENTATION
		#define PROFILING_FPRINTF(fp, msg)	fprintf(fp, msg) 	
	#else
		#define PROFILING_FPRINTF(fp, msg)	printf(msg)
	#endif

	#define PROFILING_COMMON_GLOBAL_VAR_DECL			char *str_array 			= NULL;\
														char global_prof_name[256] 	= "";
#else
	#define PROFILING_COMMON_GLOBAL_VAR_DECL
#endif /* defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND) */


#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	#define PROFILING_OBJECT_SET_CREATED_FLAG			thr->frame_stack[top_frame].object_created = FALSE;
#else
	#define PROFILING_OBJECT_SET_CREATED_FLAG			
#endif /* defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */

#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	#define PROFILING_JAVA_XML_OBJ_DATA_POP				if(thr->top_frame > 0)\
														{\
															thr->frame_stack[thr->top_frame - 1].object_created = TRUE;\
														}
#else
	#define PROFILING_JAVA_XML_OBJ_DATA_POP			
#endif /* defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */

/* NATIVE PROFILING */

#ifdef FEATURE_VM_NATIVE_PROFILING

	#if defined(NATIVE_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
		#define PROFILING_NATIVE_XML_GET_TIME_DIFF		if(native_method_stack_index < 100000)\
														{\
															if(diff_time>0)\
															{\
																native_method_stack[native_method_stack_index].java_method_stack_index	= gp->ready_queue->frame_stack[gp->ready_queue->top_frame].java_method_stack_index;\
																native_method_stack[native_method_stack_index].native_index				= gp->natv_idx_map[idx];\
																native_method_stack[native_method_stack_index].time_taken				= diff_time;\
																native_method_stack_index++;\
															}\
															total_native_call_count++;\
														}\
														else\
														{\
															PDdbg_msg("SORRY! You've reached the Profiling limit\n");\
														}
		#define PROFILING_NATIVE_XML_GLOBAL_VAR_DECL	_Native_method_stack native_method_stack[100000];\
														u32 native_method_stack_index = 1;\
														u32 total_native_call_count = 0;
	#else
		#define PROFILING_NATIVE_XML_GET_TIME_DIFF
		#define PROFILING_NATIVE_XML_GLOBAL_VAR_DECL
	#endif /* defined(NATIVE_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */

	#define PROFILING_NATIVE_GLOBAL_VAR_DECL			jboolean f_enable_native_profiling = FALSE;\
														NativeCallProfiling native_call_profiling[NATVFN_COUNT + 1];\
														PROFILING_NATIVE_XML_GLOBAL_VAR_DECL;
	
	#define PROFILING_NATIVE_INITIALIZE					ClearNativeProfilingData();
	#define PROFILING_NATIVE_GET_START_TIME				if(f_enable_native_profiling == TRUE)\
														{\
															PROFILING_GET_TIME(prev_time);\
															(NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).native_count)++;\
														}
	#define PROFILING_NATIVE_GET_TIME_DIFF				if(f_enable_native_profiling == TRUE)\
														{\
															PROFILING_GET_TIME(curr_time);\
															PROFILING_GET_TIME_DIFFERENCE(prev_time, curr_time, diff_time);\
															NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).total_time += diff_time;\
															if(NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).max_time < diff_time)\
															{\
																NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).max_time = diff_time;\
															}\
															if(NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).min_time == 0 ||\
																(NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).min_time > diff_time))\
															{\
																NATIVE_PROFILING_DATA(gp->natv_idx_map[idx]).min_time = diff_time;\
															}\
															PROFILING_NATIVE_XML_GET_TIME_DIFF;\
														}
	#define PROFILING_AUTO_CALL_VOID_NATIVE_START		ClearNativeProfilingData();\
														EnableNativeCallProfiling(TRUE);
	#define PROFILING_AUTO_CALL_VOID_NATIVE_END			EnableNativeCallProfiling(0);
#else
	#define PROFILING_NATIVE_INITIALIZE
	#define PROFILING_NATIVE_GET_START_TIME
	#define PROFILING_NATIVE_GET_TIME_DIFF
	#define PROFILING_AUTO_CALL_VOID_NATIVE_START
	#define PROFILING_AUTO_CALL_VOID_NATIVE_END
#endif /* FEATURE_VM_NATIVE_PROFILING */


/* JAVA PROFILING */

#ifdef FEATURE_VM_JAVA_PROFILING

	#ifdef OBJECT_PROFILER_XML					
		#define PROFILING_JAVA_XML_POP_IF_CONDN			 if(thr->frame_stack[thr->top_frame].object_created == TRUE)
	#elif defined NATIVE_PROFILER_XML
		#define PROFILING_JAVA_XML_POP_IF_CONDN			 if(TRUE)
	#else
		#define PROFILING_JAVA_XML_POP_IF_CONDN			 if(diff_time_java != 0)
	#endif /* OBJECT_PROFILER_XML */

	#if defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
		#define PROFILING_JAVA_XML_RESET_INDEX			thr->frame_stack[j].java_method_stack_index	= 0;
		#define PROFILING_JAVA_XML_RESET_ALL			for(j=0;j<JAVA_METHOD_STACK_MAX_INDEX;j++)\
														{\
															Java_method_stack[j].methp 			= NULL;\
															Java_method_stack[j].diff_time 		= 0xDEADBEEF;\
															Java_method_stack[j].pair_index 	= 0;\
															Java_method_stack[j].caller_index 	= 0;\
														}\
														java_method_stack_index = 1;\
														max_frame_depth 		= 1;
		#define PROFILING_JAVA_XML_WRN_VAR_DECL			jboolean print_warning = FALSE;
		#define PROFILING_JAVA_XML_CAPTURE_DATA_PUSH	if(java_method_stack_index < JAVA_METHOD_STACK_MAX_INDEX)\
														{\
															Java_method_stack[java_method_stack_index].methp = methp;\
															thr->frame_stack[top_frame].java_method_stack_index = java_method_stack_index;\
															thr->frame_stack[top_frame].frame_depth = max_frame_depth;\
															PROFILING_OBJECT_SET_CREATED_FLAG;\
															if(top_frame > 0)\
															{\
																Java_method_stack[java_method_stack_index].caller_index = thr->frame_stack[top_frame - 1].java_method_stack_index;\
															}\
															java_method_stack_index++;\
															max_frame_depth++;\
														}\
														else\
														{\
															if(print_warning == FALSE)\
															{\
																PDdbg_msg("ERROR!!! Java method profiling LIMIT reached\n");\
																print_warning = TRUE;\
															}\
														}
		#define PROFILING_JAVA_XML_CAPTURE_DATA_POP		if(java_method_stack_index < JAVA_METHOD_STACK_MAX_INDEX)\
														{\
															Java_method_stack[java_method_stack_index].methp = methp;\
															PROFILING_JAVA_XML_POP_IF_CONDN\
															{\
																PROFILING_JAVA_XML_OBJ_DATA_POP;\
																Java_method_stack[java_method_stack_index].diff_time = diff_time_java;\
																Java_method_stack[(java_method_stack_index - (((max_frame_depth - 1 - thr->frame_stack[thr->top_frame].frame_depth)*2)+1))].pair_index = java_method_stack_index;\
																java_method_stack_index++;\
															}\
															else\
															{\
																java_method_stack_index--;\
																max_frame_depth--;\
															}\
														}\
														else\
														{\
															if(print_warning == FALSE)\
															{\
																PDdbg_msg("ERROR!!! Java method profiling LIMIT reached\n");\
																print_warning = TRUE;\
															}\
														}
		#define PROFILING_AUTO_CALL_VOID_JAVA_START		ClearJavaProfilingData();\
														EnableJavaCallProfiling(1);
		#define PROFILING_AUTO_CALL_VOID_JAVA_END		EnableJavaCallProfiling(0);

		#define PROFILING_JAVA_XML_GLOBAL_VAR_DECL		_Java_method_stack Java_method_stack[JAVA_METHOD_STACK_MAX_INDEX];\
														u32 java_method_stack_index = 1;\
														u32 max_frame_depth = 1;
		#define PROFILING_JAVA_XML_SET_GLOBAL_FLAG		max_frame_depth = 1;
	#else
		#define PROFILING_JAVA_XML_RESET_INDEX
		#define PROFILING_JAVA_XML_RESET_ALL
		#define PROFILING_JAVA_XML_WRN_VAR_DECL
		#define PROFILING_JAVA_XML_CAPTURE_DATA_PUSH
		#define PROFILING_JAVA_XML_CAPTURE_DATA_POP
		#define PROFILING_AUTO_CALL_VOID_JAVA_START
		#define PROFILING_AUTO_CALL_VOID_JAVA_END
		#define PROFILING_JAVA_XML_GLOBAL_VAR_DECL
		#define PROFILING_JAVA_XML_SET_GLOBAL_FLAG
	#endif /* defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */

	#define JAVA_PROFILING_DATA(idx)      				java_call_profiling[idx]

	#define PROFILING_JAVA_GLOBAL_VAR_DECL				jboolean f_enable_java_profiling = FALSE;\
														jboolean start_java_profiling = FALSE;\
														JavaCallProfiling java_call_profiling[JAVA_CALL_PROFILING_MAX_INDEX];\
														u16 new_java_call_index = 1;\
														u16 java_call_base_index = 65535;\
														PROFILING_JAVA_XML_GLOBAL_VAR_DECL;

	#define PROFILING_JAVA_SET_GLOBAL_FLAG				if(f_enable_java_profiling == TRUE)\
														{\
															start_java_profiling = TRUE;\
															PROFILING_JAVA_XML_SET_GLOBAL_FLAG\
														}

	#define PROFILING_JAVA_RESET_GLOBAL_FLAG	        if(f_enable_java_profiling == FALSE)\
										            	{\
										            		if(start_java_profiling == TRUE)\
										            		{\
											            		start_java_profiling = FALSE;\
										            		}\
										            	}													
	
	#define PROFILING_JAVA_INITIALIZE					u32 j;\
														for(j=0;j<MCP_MAX_FRAMES;j++)\
														{\
															thr->frame_stack[j].redundant_time	= 0;\
															thr->frame_stack[j].native_time		= 0;\
															thr->frame_stack[j].prev_time_java	= 0;\
															PROFILING_JAVA_XML_RESET_INDEX;\
														}\
														PROFILING_JAVA_XML_RESET_ALL;\
														for(j = 0; j < JAVA_CALL_PROFILING_MAX_INDEX;j++)\
													    {\
													       JAVA_PROFILING_DATA(j).java_count  	= 0;\
													       JAVA_PROFILING_DATA(j).total_time	= 0;\
													       JAVA_PROFILING_DATA(j).max_time 		= 0;\
														   JAVA_PROFILING_DATA(j).link_num 		= 0;\
														   JAVA_PROFILING_DATA(j).methp 		= NULL;\
													    }\
														new_java_call_index 	= 1;\
														java_call_base_index 	= 65535;

	#define PROFILING_JAVA_VAR_DECL_PUSH				u32 java_prof_index = 0;\
														u32 prev_time_java  = 0;\
														jboolean found = FALSE;\
														PROFILING_JAVA_XML_WRN_VAR_DECL;

	#define PROFILING_JAVA_VAR_DECL_POP					int java_prof_index;\
														u32 curr_time_java=0, diff_time_java=0;\
														PROFILING_JAVA_XML_WRN_VAR_DECL;
												
	#define PROFILING_JAVA_CAPTURE_DATA_PUSH			if(start_java_profiling == TRUE)\
														{\
															if(top_frame >= 0)\
															{\
																java_prof_index = methp->meth_prop.name_id.name;\
																\
																if(JAVA_PROFILING_DATA(java_prof_index).methp != NULL && JAVA_PROFILING_DATA(java_prof_index).methp != methp)\
																{\
																	while(JAVA_PROFILING_DATA(java_prof_index).link_num != 0)\
																	{\
																		if(JAVA_PROFILING_DATA(JAVA_PROFILING_DATA(java_prof_index).link_num + java_call_base_index).methp == methp)\
																		{\
																			java_prof_index = java_call_base_index + JAVA_PROFILING_DATA(java_prof_index).link_num;\
																			found = TRUE;\
																			break;\
																		}\
																		java_prof_index = java_call_base_index + JAVA_PROFILING_DATA(java_prof_index).link_num;\
																	}\
																	\
																	if(found != TRUE)\
																	{\
																		JAVA_PROFILING_DATA(java_prof_index).link_num = new_java_call_index;\
																		java_prof_index = java_call_base_index + new_java_call_index;\
																		new_java_call_index ++;\
																	}\
																}\
																\
																(JAVA_PROFILING_DATA(java_prof_index).java_count)++;\
																JAVA_PROFILING_DATA(java_prof_index).methp = methp;\
																\
																PROFILING_GET_TIME(prev_time_java);\
																thr->frame_stack[top_frame].prev_time_java = prev_time_java;\
																PROFILING_JAVA_XML_CAPTURE_DATA_PUSH;\
															}\
														}

	#define PROFILING_JAVA_CAPTURE_DATA_POP				if(start_java_profiling == TRUE)\
														{\
															if(thr->top_frame >= 0)\
															{\
																java_prof_index = methp->meth_prop.name_id.name;\
																\
																PROFILING_GET_TIME(curr_time_java); \
																PROFILING_GET_TIME_DIFFERENCE(thr->frame_stack[thr->top_frame].prev_time_java, curr_time_java, diff_time_java);\
																\
																diff_time_java -= thr->frame_stack[thr->top_frame].native_time;\
																PROFILING_JAVA_XML_CAPTURE_DATA_POP;\
																if(thr->top_frame > 0)\
																{\
																	thr->frame_stack[(thr->top_frame - 1)].redundant_time += diff_time_java;\
																	thr->frame_stack[(thr->top_frame - 1)].native_time    += thr->frame_stack[thr->top_frame].native_time;\
																}\
																\
																diff_time_java -= thr->frame_stack[thr->top_frame].redundant_time;\
																\
																thr->frame_stack[thr->top_frame].redundant_time = 0;\
																thr->frame_stack[thr->top_frame].native_time	= 0;\
																thr->frame_stack[thr->top_frame].prev_time_java = 0;\
																\
																if(JAVA_PROFILING_DATA(java_prof_index).methp != NULL && JAVA_PROFILING_DATA(java_prof_index).methp != methp)\
																{\
																	while(JAVA_PROFILING_DATA(java_prof_index).link_num != 0)\
																	{\
																		if(JAVA_PROFILING_DATA(JAVA_PROFILING_DATA(java_prof_index).link_num + java_call_base_index).methp == methp)\
																		{\
																			java_prof_index = java_call_base_index + JAVA_PROFILING_DATA(java_prof_index).link_num;\
																			break;\
																		}\
																		java_prof_index = java_call_base_index + JAVA_PROFILING_DATA(java_prof_index).link_num;\
																	}					\
																}\
																		\
																JAVA_PROFILING_DATA(java_prof_index).total_time += diff_time_java;\
																if(JAVA_PROFILING_DATA(java_prof_index).max_time < diff_time_java)\
																{\
																	JAVA_PROFILING_DATA(java_prof_index).max_time = diff_time_java;\
																}\
															}\
														}
	#define PROFILING_JAVA_GET_START_TIME				if(start_java_profiling == TRUE)\
														{\
															PROFILING_GET_TIME(prev_time_native);\
														}
	#define PROFILING_JAVA_GET_TIME_DIFF				if(start_java_profiling == TRUE)\
														{\
															PROFILING_GET_TIME(curr_time_native);\
															PROFILING_GET_TIME_DIFFERENCE(prev_time_native, curr_time_native, diff_time_native);\
															gp->ready_queue->frame_stack[gp->ready_queue->top_frame].native_time += diff_time_native;\
														}
#else
	#define JAVA_PROFILING_DATA(idx)
	#define PROFILING_JAVA_GLOBAL_VAR_DECL
	#define PROFILING_JAVA_SET_GLOBAL_FLAG
	#define PROFILING_JAVA_RESET_GLOBAL_FLAG
	#define PROFILING_JAVA_INITIALIZE
	#define PROFILING_JAVA_VAR_DECL_PUSH
	#define PROFILING_JAVA_VAR_DECL_POP
	#define PROFILING_JAVA_CAPTURE_DATA_PUSH
	#define PROFILING_JAVA_CAPTURE_DATA_POP
	#define PROFILING_JAVA_GET_START_TIME
	#define PROFILING_JAVA_GET_TIME_DIFF
#endif /* FEATURE_VM_JAVA_PROFILING */


/* OBJECT PROFILING */

#ifdef FEATURE_VM_OBJECT_PROFILING

	#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
		#define PROFILING_OBJECT_READ_FILE				read_obj_breakpoints_from_file();
		#define PROFILING_OBJECT_ON_DEMAND_COMPACT		if(object_file_present == TRUE && event_mchai_object_profiling == TRUE)\
														{\
															delete_app_call_index(mchaiObjData[table_index].mchai_java_call_stack_id);\
														}
		#define PROFILING_OBJECT_ON_DEMAND_ALLOCATE		if(object_file_present == TRUE && event_mchai_object_profiling == TRUE)\
														{\
															for(i=0;i<num_objects_in_object_file;i++)\
															{\
																if( strcmp(get_cls_name(gp,GET_OBJTYPE(retval)),object_array[i]) == 0 )\
																{\
																	mchaiObjData[obj_slot].mchai_java_call_stack_id = Store_app_call_stack();\
																	break;\
																}\
															}\
														}
	#else
		#define PROFILING_OBJECT_READ_FILE
		#define PROFILING_OBJECT_ON_DEMAND_COMPACT
		#define PROFILING_OBJECT_ON_DEMAND_ALLOCATE
	#endif /* defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK) */

	#if !defined(__JAVA_PROFILE__) && defined(FEATURE_VM_OBJECT_PROFILING)
		#define PROFILING_OBJECT_ALLOC_DECL				/* Extracting methp pointer for the object */\
														FDMethod *methp = NULL;\
														VM_Thread *thr = gp->thread_info;\
														StackFrame *st_fr = thr->frame_stack;\
														if(st_fr){\
															methp = st_fr[thr->top_frame].methp;\
														}
	#else
		#define PROFILING_OBJECT_ALLOC_DECL
	#endif /* !defined(__JAVA_PROFILE__) && defined(FEATURE_VM_OBJECT_PROFILING) */

	
	#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
		#define PROFILING_OBJECT_XML_ALLOCATE			if(gp->ready_queue != NULL)\
														{\
															mchaiObjData[obj_slot].java_stack_index = gp->ready_queue->frame_stack[gp->ready_queue->top_frame].java_method_stack_index;\
															gp->ready_queue->frame_stack[gp->ready_queue->top_frame].object_created = TRUE;\
														}
	#else
		#define PROFILING_OBJECT_XML_ALLOCATE
	#endif /* OBJECT_PROFILER_XML || JAVA_PROFILER_MASK */

	#ifdef XML_LOG_REDIRECT_TO_FILE
		#define PROFILING_OBJECT_PRINT_HEAP_STATS		PDdbg_msg("<!-- Java Heap Usage Summary \n");\
													    PDdbg_msg("Total Java Heap: %d\n", javaTotalMemory);\
													    PDdbg_msg("Free Java Heap : %d\n", javaFreeMem);\
													    PDdbg_msg("Total No. of objects Alive in Heap: %d\n\n", (MCP_OBJTABLE_SIZE - gp->free_slots));\
													    PDdbg_msg("-->");
	#else
		#define PROFILING_OBJECT_PRINT_HEAP_STATS
	#endif /* XML_LOG_REDIRECT_TO_FILE */

	#define PROFILING_OBJECT_GLOBAL_VAR_DECL			/* This is the global variable for enabling/disabling EVENT based profiling of MCHAI objects*/\
														jboolean event_mchai_object_profiling = FALSE;\
														mchaiObjectData mchaiObjData[65534];\
														/* Memory consumption for above array of structures: 24 * 65534 = 157216 bytes = 1.5MB */

	#define	PROFILING_OBJECT_INITIALIZE					clear_mchai_object_profiling();\
														PROFILING_OBJECT_READ_FILE;
	#define PROFILING_OBJECT_COMPACT					/* Removing the object entry from the MCHAI object profiling global structure */\
														mchaiObjData[table_index].valid = FALSE;\
														mchaiObjData[table_index].size = 0;\
														PROFILING_OBJECT_ON_DEMAND_COMPACT;\
														if(event_mchai_object_profiling == TRUE)\
														{\
															mchaiObjData[table_index].event_valid = FALSE;\
														}
	#define PROFILING_OBJECT_ALLOCATE					/* Adding an object entry to the MCHAI object profiling global structure */\
														mchaiObjData[obj_slot].valid	= TRUE;\
														mchaiObjData[obj_slot].obj		= retval;\
														mchaiObjData[obj_slot].size 	= (objsize*4);\
														mchaiObjData[obj_slot].methp	= methp;\
														if(event_mchai_object_profiling == TRUE)\
														{\
															mchaiObjData[obj_slot].event_valid	= TRUE;\
														}\
														PROFILING_OBJECT_XML_ALLOCATE;\
														PROFILING_OBJECT_ON_DEMAND_ALLOCATE;
	#define PROFILING_OBJECT_ALLOC_STRING				/* Updating the size for String object in the MCHAI object profiling global structure*/\
														mchaiObjData[(u16)(obj & 0xFFFFL)].size += ((u16)(new_len+1)*4);
	#define PROFILING_OBJECT_GET_HEAP_STATS				/* GC is done compulsorily before printing the views so that we get the data of only those objects which are alive in heap*/\
														collect_garbage(gp);\
													    javaFreeMem = Java_com_nds_lang_Runtime_freeMemory(gp, 0);\
													    javaTotalMemory = Java_com_nds_lang_Runtime_totalMemory(gp, 0);
	
	#define PROFILING_OBJECT_PRINT_PROF_DATA			/* Profiling views are printed on an exception */\
														PROFILING_OBJECT_PRINT_HEAP_STATS;\
														print_mchai_object_profiling(TRUE);
#else
	#define PROFILING_OBJECT_GLOBAL_VAR_DECL
	#define PROFILING_OBJECT_INITIALIZE
	#define PROFILING_OBJECT_COMPACT
	#define PROFILING_OBJECT_ALLOCATE
	#define PROFILING_OBJECT_ALLOC_STRING
	#define PROFILING_OBJECT_ALLOC_DECL
	#define PROFILING_OBJECT_GET_HEAP_STATS
	#define PROFILING_OBJECT_PRINT_PROF_DATA
#endif /* FEATURE_VM_OBJECT_PROFILING */


/* JAVA CALL STACK ON DEMAND */

#ifdef JAVA_CALL_STACK_ON_DEMAND

	#ifdef OBJECT_JAVA_CALL_STACK
		#define PROFILING_ON_DEMAND_OBJECT_GLOBAL_VAR_DECL\
														jboolean object_file_present = FALSE;\
														int num_objects_in_object_file = 0;\
														char object_array[MAX_OBJECTS_IN_OBJECT_FILE][50];
	#else
		#define PROFILING_ON_DEMAND_OBJECT_GLOBAL_VAR_DECL
	#endif /* OBJECT_JAVA_CALL_STACK */
	
	#define PROFILING_ON_DEMAND_INITIALIZE				delete_app_call_stack();
	#define PROFILING_ON_DEMAND_GLOBAL_VAR_DECL			int max_index 	= 0;\
														int next_free 	= 1;\
														_Java_Call_Stack Java_Call_Stack[JAVA_CALL_STACK_MAX];\
														PROFILING_ON_DEMAND_OBJECT_GLOBAL_VAR_DECL;
#else
	#define PROFILING_ON_DEMAND_INITIALIZE
	#define PROFILING_ON_DEMAND_GLOBAL_VAR_DECL	
#endif /* JAVA_CALL_STACK_ON_DEMAND */



#if defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)
	#define PROFILING_INITIALIZE						PROFILING_NATIVE_INITIALIZE;\
														PROFILING_JAVA_INITIALIZE;\
														PROFILING_OBJECT_INITIALIZE;\
														PROFILING_ON_DEMAND_INITIALIZE;

#else
	#define PROFILING_INITIALIZE
#endif /* defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)*/


/* DEFINES ----------------------------------------------------------------   END */

/* Declarations ----------------------------------------------------------- START */

#ifdef FEATURE_VM_NATIVE_PROFILING
	typedef struct{
	    u32 native_count;   /* Number of times a native call made */
	    u32 total_time;     /* Total time taken for each native call */
	    u32 min_time;       /* Min time taken for each native call */
	    u32 max_time;       /* Max time taken for each native call */
	}NativeCallProfiling;
#if defined(NATIVE_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	typedef struct{
		u32 java_method_stack_index;
		u16 native_index;
		u32 time_taken;
		jboolean processed;
	}_Native_method_stack;
#endif /* defined(NATIVE_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */ 
#endif /* FEATURE_VM_NATIVE_PROFILING */

#ifdef FEATURE_VM_JAVA_PROFILING
	typedef struct{
	    u32 java_count;     /* Number of times a java call is made */
	    u32 total_time;     /* Total time taken for each java call */
	    u32 max_time;       /* Max time taken for each java call */
		FDMethod* methp;	/* The methp pointer for each method */
		u16 link_num;
	} JavaCallProfiling;
#if defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	typedef struct{
		FDMethod* methp;
		u32 diff_time;
		u32 pair_index;
		u32 caller_index;
	}_Java_method_stack;
#endif /* defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */
#endif /* FEATURE_VM_JAVA_PROFILING */

#ifdef FEATURE_VM_OBJECT_PROFILING
	/* 	The below array of structures holds the critical data for each object and it is used to print the profiling views later.
	Each index of the array is associated with an object slot and holds the data corresponding to that object*/
typedef struct{
	jboolean valid;			/* This flag determines whether an object is alive or not. The flag is SET when an object is created and unset when it is garbage collected */
	jboolean event_valid;	/* Same as above but only when EVENT based mchai object profiling is enabled */
	jboolean processed;		/* This flag is used while printing the profiling views */
	ObjRef obj;				/* This is to store the object (reference)*/
	unsigned long int size;	/* This stores the size of the object */
	FDMethod* methp;		/* This stores the corresponding methp pointer of the object */
#if defined(JAVA_CALL_STACK_ON_DEMAND) && defined(OBJECT_JAVA_CALL_STACK)
	u32 mchai_java_call_stack_id;
#endif
#if defined(OBJECT_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	u32 java_stack_index;
#endif
}mchaiObjectData;
#endif /* FEATURE_VM_OBJECT_PROFILING */


#ifdef JAVA_CALL_STACK_ON_DEMAND	
	typedef struct{
	FDMethod* methp_array[MCP_MAX_FRAMES];
	u16 max_col;
	jboolean free;
	}_Java_Call_Stack;	
#endif /* JAVA_CALL_STACK_ON_DEMAND */

/* Declarations -----------------------------------------------------------   END */


/* Function Prototypes ---------------------------------------------------- START */

#ifdef FEATURE_VM_NATIVE_PROFILING
	void EnableNativeCallProfiling(u8 enable);
	void PrintNativeProfilingData(void);
	void ClearNativeProfilingData(void);
#ifdef NATIVE_PROFILER_XML
	void print_native_java_method_stack(void);
	char* get_native_method_name_xml_specific(u16 idx);
#endif /* NATIVE_PROFILER_XML */
#endif  /* FEATURE_VM_NATIVE_PROFILING */

#ifdef FEATURE_VM_JAVA_PROFILING
	void EnableJavaCallProfiling(u8 enable);
	void PrintJavaProfilingData(void);
	void ClearJavaProfilingData(void);
#if defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK)
	void ClearJavaCallStack(void);
	void print_java_method_stack(void);
#endif /* defined(JAVA_PROFILER_XML) || defined(JAVA_PROFILER_MASK) */
#endif /* FEATURE_VM_JAVA_PROFILING */

#ifdef JAVA_CALL_STACK_ON_DEMAND
	u32 Store_app_call_stack();
	u32 find_free_slot();
	void print_app_call_stack(u16 index, FILE *fp);
	void delete_app_call_index(int index);
	void delete_app_call_stack(void);
#ifdef OBJECT_JAVA_CALL_STACK
	void read_obj_breakpoints_from_file(void);
#endif /* OBJECT_JAVA_CALL_STACK */
#endif /* JAVA_CALL_STACK_ON_DEMAND */

#ifdef FEATURE_VM_OBJECT_PROFILING
#ifdef OBJECT_PROFILER_XML
	void print_object_java_method_stack(jboolean print_all);
#endif /* OBJECT_PROFILER_XML */
#endif /* FEATURE_VM_OBJECT_PROFILING */

#if defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)
	char* get_method_name_xml_specific(FDMethod* methp);
#endif /* defined(FEATURE_VM_NATIVE_PROFILING) || defined(FEATURE_VM_JAVA_PROFILING) || defined(FEATURE_VM_OBJECT_PROFILING) || defined(JAVA_CALL_STACK_ON_DEMAND)*/

jboolean Mchai_is_object_profiling_supported(void);
void enable_event_mchai_object_profiling(void);
void disable_event_mchai_object_profiling(void);
void print_event_mchai_object_profiling(void);
void print_event_mchai_object_profilingAll(void);
void clear_event_mchai_object_profiling(void);
void clear_mchai_object_profiling(void);
void print_mchai_object_profiling(jboolean print_all);
unsigned long int get_mchai_object_profiling_total_size(void);


/* Function Prototypes -----------------------------------------------------  END */


/* PROFILING RELATED ------------------------------------------------------------------------------ END */
#endif

