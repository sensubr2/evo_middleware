/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdlib.h>
#include <string.h>
#include "systemalarm.h"
#include "diag_log.h"
#include "memman_api.h"

/* project include files */
#include "asm_common.h"
#include "asm_mpl_fsm.h"
#include "asm_debug.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
 
/* some definitions for memman */ 
#define FSM_START_NUM_OF_DEFINITIONS 5u			/* TODO: change this if more modules use FSM */ 
#define FSM_STEP_NUM_OF_DEFINITIONS	 2u			/* if the above is correctly set no need for this at all */
#define FSM_START_NUM_OF_INSTANCES	 10u		/* initial number of fsm instances */ 
#define FSM_STEP_NUM_OF_INSTANCES	 5u		


/* State transition. Contains the new state and the action to be taken. */
typedef struct fsm_trans {
    uint16_t new_state;           /* new state */
    ASM_FSM_ACTION action;       /* action on this transition */
} FSM_TRANS;

/* Timeout. Contains the timeout milli and the input to be generated upon timeout. */
typedef struct fsm_timer 
{
    uint32_t   milli;
    uint16_t input;
} FSM_TIMER;


/* fsm definition structure */
typedef struct _fsm_definition 
{ 
  ASM_FSM_DEFINITION_INFO def_info;

  uint16_t     min_state, max_state, num_states;
  uint16_t     min_input, max_input, num_inputs;

  FSM_TRANS   *table;        /* transitions table in size of states_num*inputs_num */
  FSM_TIMER   *timeouts;     /* timeouts array in size of states_num */

  uint16_t instances_count;   /* number of live instances of this FSM definition */
} FSM_DEFINITION; 

 

/* FSM internal control structure - per instance. */
typedef struct _fsm
{  
    ASM_FSM_INIT    init;                /* initialization data */ 

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
int8_t		  name[ASM_FSM_MAX_INSTANCE_NAME_LEN];  /* name of instance */
#endif

    uint16_t    state_offset;        /* current state of the FSM */
    uint16_t    input_offset;        /* input value that will be processed */
    bool		input_available;     /* true if input is available, false otherwise */

	uint16_t     timeout_input;		  /* input to be sent as callback paramter when timeout */
    SYSTEMALARM_ALARM_HANDLE   alarm_handle;	 /* alarm used for timeout */
	
	bool		 alarm_expected;	  /* true after alarm is set, false if alarm is not set, cancled or timed out */
	bool         in_action;           /* when action is preformed this flag is true */
	
} *FSM_T;

 

/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID
/*lint -e927 need to be int8_t* because fsm uses this type (standarts of Fusion)*/
static int8_t *par_err = (int8_t *)"ER_FSM_101: Parameters error";
static int8_t *mem_err = (int8_t *)"ER_FSM_102: unable to allocate/free memory";
static int8_t *ins_err = (int8_t *)"ER_FSM_103: Instances still alive - can't destroy definition";
static int8_t *act_err = (int8_t *)"ER_FSM_104: ASM_FSM_Input was called while executing action function";
static int8_t *act2_err = (int8_t *)"ER_FSM_105: ASM_FSM_SetNextInput was called not from action function";
 /*lint +e927 need to be int8_t* because fsm uses this type (standarts of Fusion)*/
 
static MEMMAN_API_MemoryPoolHandle* AsmMemoryPool = NULL;

/* memman allocator for FSM definitions */ 
static MEMMAN_API_Allocator *p_definitions_allocator = NULL;

/* memman allocator for FSM instances */
static MEMMAN_API_Allocator *p_instances_allocator = NULL;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void _fsm_error(const int8_t *msg);      /* reports a fatal error and exits */


/* forward declartions */
static SYSTEM_STATUS ASM_FSMRun(ASM_FSM_INSTANCE_HANDLE fsm_h);

static SYSTEM_STATUS FSMSetState(ASM_FSM_INSTANCE_HANDLE fsm_h,
							     uint16_t state);

static void FSMTimeout(SYSTEMALARM_ALARM_HANDLE handle,usWord_t data);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
/*---------------------------------------------------------------------------*/ 
/* print the string corresponding with a given state */
static char *TraceState(const struct _fsm* fsm,uint16_t state) 
{ 
	char *ret = "<End State>";
    uint32_t i;
	FSM_DEFINITION* def; 

/*	DIAG_DECLARE_FUNCTION("TraceState");
*/
	/* get the FSM definition */
	def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);

    for (i = 0u; i < def->def_info.num_entries; i++) 
	{
		if (def->def_info.entries[i].state == state) 
		{ 
			ret = def->def_info.entries[i].state_str;
			break;
		}
	}

    return ret;
}
/* print the string corresponding with a given input */
/*---------------------------------------------------------------------------*/
static char *TraceInput(const struct _fsm*   fsm,
                        uint16_t input)
/*!<
  \Description:
  \Parameters:
      \- fsm :
      \- input :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	char *ret = "<unused>";
    uint32_t i;
	FSM_DEFINITION* def; 

/*	DIAG_DECLARE_FUNCTION("TraceInput");
*/
	 /* get the FSM definition */
	def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);
    
	for (i = 0u; i < def->def_info.num_entries; i++) 
	{
		if (def->def_info.entries[i].input == input) 
		{
			ret = def->def_info.entries[i].input_str;
			break;
		}
	}
 
    return ret;
}
#endif
/* alarm callback function */
/*---------------------------------------------------------------------------*/
static void FSMTimeout(SYSTEMALARM_ALARM_HANDLE handle,usWord_t data) 
{ 

	/* avoid comiler warning, of not using this formal parameter*/
	/* handle = handle; */
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    FSM_T fsm = (FSM_T)data; /*lint !e923
		this should be fixed later, currently this is protected by assert in the start of VRM_FSM_Init function */
	DIAG_DECLARE_FUNCTION("FSMTimeout");

    (fsm->init.timeout_callback)(fsm->init.data, fsm->timeout_input);


	/* wait, in what context this function is called? 
	   if it is a different thread than the ASM's, than there could be a race condition 
	   here*/ 

	fsm->alarm_expected = false;

	/* inject input */    
	stat = ASM_FSM_Input((ASM_FSM_INSTANCE_HANDLE)fsm,fsm->timeout_input); 

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
	if (!SYSTEM_STATUS_IS_OK(stat)) 
	{
		ASM_LOG_ERROR_1("fail to inject FSM input upon timeout. fsm name: %s",(char *)fsm->name);
	}
#else
	if (!SYSTEM_STATUS_IS_OK(stat)) 
	{
		ASM_LOG_ERROR_0("fail to inject FSM input upon timeout.");
	}
#endif

	return; 
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_Init(MEMMAN_API_MemoryPoolHandle* phMemoryPool) 
{ 
  
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	/*  DIAG_DECLARE_FUNCTION("ASM_FSM_Init");
	*/

	AsmMemoryPool = phMemoryPool;

	/* allocate memory for definitions */
	p_definitions_allocator = MEMMAN_API_CreateAllocatorP(AsmMemoryPool,(uint32_t)sizeof(FSM_DEFINITION)/* elemSize */,
		FSM_START_NUM_OF_DEFINITIONS  /* elemNumber */, FSM_STEP_NUM_OF_DEFINITIONS   /* numberIncrement */);

	if (NULL == p_definitions_allocator) 
	{ 	 
		_fsm_error(mem_err); 
		stat = ASM_COMMON_STATUS_FAILURE;    
	} 

	/* allocate memory for instances */
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{ 
		p_instances_allocator =  MEMMAN_API_CreateAllocatorP(AsmMemoryPool, (uint32_t)sizeof(struct _fsm)/* elemSize */,
			FSM_START_NUM_OF_INSTANCES  /* elemNumber */, FSM_STEP_NUM_OF_INSTANCES   /* numberIncrement */);
		/* sanity check */
		if (NULL == p_instances_allocator) 
		{  
			/* assert */ 
			_fsm_error(mem_err);  

			/* destroy definitions allocator */ 
			(void)MEMMAN_API_DestroyAllocatorP(AsmMemoryPool,p_definitions_allocator); 

			stat = ASM_COMMON_STATUS_FAILURE;  
		} 
	} 
	return stat;
} 

/*===========================================================================*/

SYSTEM_STATUS ASM_FSM_Term() 
{ 
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	SYSTEM_STATUS stat_memman = MEMMAN_API_STATUS_OK;

	/*  DIAG_DECLARE_FUNCTION("ASM_FSM_Term");
	*/
	/* destroy memman definitions allocator */
	if ((AsmMemoryPool != NULL) && (p_definitions_allocator != NULL) )
	{
		stat_memman = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool,p_definitions_allocator); 
		if (!SYSTEM_STATUS_IS_OK(stat_memman)) 
		{ 
			_fsm_error(mem_err); 
			stat = ASM_COMMON_STATUS_FAILURE;
		} 
	} 

	/* destroy memman instances allocator */
	if ((AsmMemoryPool != NULL) && (p_instances_allocator != NULL))
	{  
		stat_memman = MEMMAN_API_DestroyAllocatorP(AsmMemoryPool,p_instances_allocator);

		if (!SYSTEM_STATUS_IS_OK(stat_memman)) 
		{ 
			_fsm_error(mem_err); 
			stat = ASM_COMMON_STATUS_FAILURE;
		} 

		AsmMemoryPool = NULL;
	} 

	return stat;
} 
/*===========================================================================*/
static SYSTEM_STATUS FSMSetState(ASM_FSM_INSTANCE_HANDLE fsm_h,
							     uint16_t state)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	FSM_DEFINITION* def = NULL; 
	FSM_T fsm = (FSM_T)fsm_h;
    uint16_t state_offset = 0u;
	SYSTEMALARM_ALARM_INFO info;
	SYSTEM_STATUS alarm_stat;

	DIAG_DECLARE_FUNCTION("ASM_FSM_SetState");

	/* check FSM is not performing an action */
	if (fsm->in_action)
	{
		stat = ASM_COMMON_STATUS_FAILURE;
	}
	

	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		/* get the FSM definition */
		def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle); 

		/* calculate the state offset */
		state_offset = state - def->min_state; 
		  
		/* check validity */
		if (state_offset >= def->num_states) 
		{  
			_fsm_error(par_err); 
			stat = ASM_COMMON_STATUS_FAILURE;
		}
	}

	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		/* set the new state */
		fsm->state_offset = state_offset;

		/* set the input that is injected when timeout from this state */
		fsm->timeout_input = def->timeouts[state].input;	/*lint !e613 def pointer is set in the previous if status is OK section*/

		/* cancel previous alarm if needed */
		if (true == fsm->alarm_expected) 
		{ 
			alarm_stat = SYSTEMALARM_Cancel(fsm->alarm_handle); 
 
#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
			if (!SYSTEM_STATUS_IS_OK(alarm_stat)) 
			{
				ASM_LOG_ERROR_1("Previous alarm could not be canceled. fsm->name: %s",(char *)fsm->name);
			}
#endif
			fsm->alarm_expected = false;
		} 
	  	  
		/* do we need to set a new alarm? */ 
		if (0u != def->timeouts[state].milli) /*lint !e613 def pointer is set in the previous if status is OK section*/
		{
	
			/* set the alarm */ 
			info.alarm_data.rel_info.callback = FSMTimeout;
			info.alarm_data.rel_info.user_data = (usWord_t)fsm_h; /*lint !e923 we use user_data param of alarm which is unsigned long,
	but user data that we want to pass is actually (unsigned) pointer to fsm. we have to cast.*/
			info.alarm_data.rel_info.is_repeating = false;
			info.alarm_data.rel_info.timeout = def->timeouts[state].milli; /*lint !e613 def pointer is set in the previous if status is OK section*/

			info.is_absolute = false;

			fsm->alarm_expected = true;

			/* set the alarm */ 	
			alarm_stat = SYSTEMALARM_Set(&info,&(fsm->alarm_handle)); 

			if (SYSTEMALARM_STATUS_OK != alarm_stat) 
			{ 
				ASM_LOG_FATAL_0("Alarm counld not be set"); 

				fsm->alarm_expected = false;
			}		 
		} 
	} 	 

	return stat; 
}


/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_SetName(ASM_FSM_INSTANCE_HANDLE fsm_h,
							  const int8_t *name) 
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	FSM_T fsm = (FSM_T)fsm_h;

/*	DIAG_DECLARE_FUNCTION("ASM_FSM_SetName"); 	 
*/
	if (fsm == NULL)
	{
		stat = ASM_COMMON_STATUS_FAILURE;
	}
	else
	{
#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
		strncpy ((char *)fsm -> name, (	char *)name, ASM_FSM_MAX_INSTANCE_NAME_LEN);
#endif
	}

	return stat;
}



/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_CreateDefinition(const ASM_FSM_DEFINITION_INFO* pFSM_definition_info,
									   ASM_FSM_DEFINITION_HANDLE* pHandle)  
{

    uint16_t     i = 0u;
    uint16_t     count = 0u;
    uint16_t     offset;
    uint16_t     state;
    uint16_t     first_state;
    uint16_t     last_state;
    ASM_FSM_ENTRY   *pEntry;
    FSM_TRANS   *pTrans;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	FSM_DEFINITION* fsm_definition = NULL;

    DIAG_DECLARE_FUNCTION("ASM_FSM_CreateDefinition");


	/* Check for parameter errors */
	if ((AsmMemoryPool == NULL) || (pFSM_definition_info->entries == 0))
	{
		_fsm_error(par_err); 
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	/* allocate space for definition structure */ 
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		fsm_definition = (FSM_DEFINITION*)MEMMAN_API_AllocElementP(AsmMemoryPool, p_definitions_allocator);
	}

    /* check for allocation error */
	if (fsm_definition == NULL)
	{ 
		if(SYSTEM_STATUS_IS_OK(stat))
		{
			_fsm_error(mem_err); 
			stat = ASM_COMMON_STATUS_FAILURE;
		}
	}
	else
	{
		/* set definition info */ 
		if (SYSTEM_STATUS_IS_OK(stat))	
		{ 
			/* copy info */
			fsm_definition->def_info.entries = pFSM_definition_info->entries;
			fsm_definition->def_info.num_entries = pFSM_definition_info->num_entries; 
			fsm_definition->def_info.timeouts = pFSM_definition_info->timeouts; 
			fsm_definition->def_info.num_timeouts = pFSM_definition_info->num_timeouts;

			/* no instances at this time */ 
			fsm_definition->instances_count = 0u; 

			/* Scan for the range of states and inputs */
			fsm_definition->min_state = 0xFFFF;
			fsm_definition->min_input = 0xFFFF;
			fsm_definition->max_state = 0u;
			fsm_definition->max_input = 0u;

			for (i = 0u; i < pFSM_definition_info->num_entries; i++) 
			{
				if ((pFSM_definition_info->entries[i].state != ASM_FSM_ILLEGAL_STATE) &&
					(pFSM_definition_info->entries[i].state != ASM_FSM_ALL_STATES )   ) 
				{

					if (pFSM_definition_info->entries[i].state < fsm_definition->min_state)
					{
						fsm_definition->min_state = pFSM_definition_info->entries[i].state;
					}
					if (pFSM_definition_info->entries[i].state > fsm_definition->max_state)
					{
						fsm_definition->max_state = pFSM_definition_info->entries[i].state;
					}
					if (pFSM_definition_info->entries[i].new_state < fsm_definition->min_state)
					{
						fsm_definition->min_state = pFSM_definition_info->entries[i].new_state;
					}
					if (pFSM_definition_info->entries[i].new_state > fsm_definition->max_state)
					{
						fsm_definition->max_state = pFSM_definition_info->entries[i].new_state;
					}
				}

				if (pFSM_definition_info->entries[i].input < fsm_definition->min_input)
				{
					fsm_definition->min_input = pFSM_definition_info->entries[i].input;
				}
				if (pFSM_definition_info->entries[i].input > fsm_definition->max_input)
				{
					fsm_definition->max_input = pFSM_definition_info->entries[i].input;
				}
			}

			fsm_definition->num_states = (fsm_definition->max_state - fsm_definition->min_state) + 1u;
			fsm_definition->num_inputs = (fsm_definition->max_input - fsm_definition->min_input) + 1u;
			count = fsm_definition->num_states * fsm_definition->num_inputs;
		}

		if (SYSTEM_STATUS_IS_OK(stat)) 
		{ 
	  
			/* Allocate the states table */
			fsm_definition->table = (FSM_TRANS *)MEMMAN_API_CallocStaticP(AsmMemoryPool,
			(uint32_t)count, (uint32_t)sizeof(FSM_TRANS));


			/* check for allocation error */
			if (fsm_definition->table == 0) 
			{
				/* assert */ 
				_fsm_error(mem_err);

				(void)MEMMAN_API_FreeElementP(AsmMemoryPool, p_definitions_allocator, fsm_definition);
			
				fsm_definition = NULL;

				stat = ASM_COMMON_STATUS_FAILURE;
			}
		} 

		if (SYSTEM_STATUS_IS_OK(stat)) 
		{ 

			/* Allocate a timeouts array, setting all elements to 0 */
			fsm_definition->timeouts = (struct fsm_timer *)MEMMAN_API_CallocStaticP(AsmMemoryPool,
				(uint32_t)fsm_definition->num_states, (uint32_t)sizeof(struct fsm_timer));
		
			/* check for allocation error */ 
			if (fsm_definition->timeouts == 0) 
			{ 
					/* free previous allocated resources */ 
				(void)MEMMAN_API_FreeStaticP(AsmMemoryPool, (void*)fsm_definition->table); 

				/* free the definition */ 
				(void)MEMMAN_API_FreeElementP(AsmMemoryPool, p_definitions_allocator, fsm_definition);			    

				fsm_definition = 0;
				_fsm_error(mem_err); 
				stat = ASM_COMMON_STATUS_FAILURE;
			}
		}

		if (SYSTEM_STATUS_IS_OK(stat)) 
		{
			/* initialize the entries in the table */
			for (i = 0u; i < count; i++)  
			{
				fsm_definition->table[i].new_state = ASM_FSM_ILLEGAL_STATE;
			}
	   
			/* Fill the table */
			for (i = 0u; i < pFSM_definition_info->num_entries; i++) 
			{
				pEntry = pFSM_definition_info->entries + i;

				if (pEntry->state == ASM_FSM_ALL_STATES) 
				{
					first_state = fsm_definition->min_state;
					last_state = fsm_definition->max_state;
				}
				else 
				{
					first_state = pEntry->state;
					last_state = pEntry->state;
				}
				for (state = first_state; state <= last_state; state++) 
				{
					offset = (fsm_definition->num_inputs * (state - fsm_definition->min_state)) + (pEntry->input - fsm_definition->min_input);
					pTrans = fsm_definition->table + offset;

					/* we keep the states offsets, rather than the states themself */
					pTrans->new_state = pEntry->new_state - fsm_definition->min_state;
					pTrans->action = pEntry->action;
				}
			}
		

			/* Fill the timeouts array */
			for (i = 0u; i < pFSM_definition_info->num_timeouts; i++) 
			{
				state = pFSM_definition_info->timeouts[i].state - fsm_definition->min_state;
				fsm_definition->timeouts[state].input = pFSM_definition_info->timeouts[i].input;
				fsm_definition->timeouts[state].milli = pFSM_definition_info->timeouts[i].milli;
			}    

			/* set the returned handle */ 
			*pHandle = (ASM_FSM_DEFINITION_HANDLE)fsm_definition;
		} 
	}
	if (!SYSTEM_STATUS_IS_OK(stat)){
		*pHandle = ASM_FSM_ILLEGAL_DEFINITION;
	}

    return stat;		
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_DestroyDefinition(ASM_FSM_DEFINITION_HANDLE fsm_def_handle) 
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK; 
	FSM_DEFINITION* def = NULL; 

	/*  DIAG_DECLARE_FUNCTION("ASM_FSM_DestroyDefinition");
	*/
	/* sanity checking */ 

	if ((AsmMemoryPool == NULL) || (ASM_FSM_ILLEGAL_DEFINITION == fsm_def_handle))
	{
		_fsm_error(par_err);
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		def = (FSM_DEFINITION*)fsm_def_handle;
	}

	if(def == NULL)
	{
		_fsm_error(ins_err);  
		stat = ASM_COMMON_STATUS_FAILURE;
	}
	else
	{
		/* do not allow to free space while there are live instances */ 
		if (def->instances_count > 0u) 
		{ 
			_fsm_error(ins_err);  
			stat = ASM_COMMON_STATUS_FAILURE;
		}

		/* free allocated space */
		if (SYSTEM_STATUS_IS_OK(stat)) 
		{
			/* free the states table */ 	   
			(void)MEMMAN_API_FreeStaticP(AsmMemoryPool, (void*)def->table); 	 

			/* free the definition time outs table */ 	   
			(void)MEMMAN_API_FreeStaticP(AsmMemoryPool, (void*)def->timeouts); 

			/* free the definition */
			(void)MEMMAN_API_FreeElementP(AsmMemoryPool, p_definitions_allocator,(void*)def);			    
		} 
	}    
	return stat;
} 


/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_CreateInstance(const ASM_FSM_INIT *pInit,
									 ASM_FSM_INSTANCE_HANDLE *pHandle)
{	 
	FSM_DEFINITION* def; 
	SYSTEM_STATUS	stat = ASM_COMMON_STATUS_OK; 
    FSM_T			new_fsm = 0;

	
    DIAG_DECLARE_FUNCTION("ASM_FSM_CreateInstance");

	/* sanity checking */ 
	if ((AsmMemoryPool == NULL) || (pInit == NULL) || (pInit->fsm_definition_handle == ASM_FSM_ILLEGAL_DEFINITION)) 
	{
		_fsm_error(par_err);  
		stat = ASM_COMMON_STATUS_FAILURE;
	} 

    /* Allocate FSM instance */
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		new_fsm = (FSM_T)MEMMAN_API_AllocElementP(AsmMemoryPool, p_instances_allocator);

		/* check for allocation error */
		if (NULL == new_fsm) 
		{ 		
			_fsm_error(mem_err);
			stat = ASM_COMMON_STATUS_FAILURE; 
		}
	}

	/* initialize the allocated structure */
    if (SYSTEM_STATUS_IS_OK(stat) ) 
	{
		/* copy the initialization data */
		memcpy(&(new_fsm->init), pInit, sizeof(ASM_FSM_INIT));/*lint !e668 pInit pointer is checked at start of the function and the status is changed accordingly */

		/* set the name to null string */
		#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
		*(new_fsm->name) = 0;    
		#endif
		new_fsm->input_available = false;

		/* get the FSM definition */
		def = (FSM_DEFINITION*)(new_fsm->init.fsm_definition_handle);

		/* increase instance count for the used definition */


		new_fsm->in_action = false;

		/* alarm is not valid */ 
		new_fsm->alarm_expected = false;

		/* set the initial state */
		stat = FSMSetState((ASM_FSM_INSTANCE_HANDLE)new_fsm, (uint16_t)(new_fsm->init.init_state - def->min_state));

		/* consider error case */
		if (!SYSTEM_STATUS_IS_OK(stat)) 
		{
			/* free the instance */ 
			(void)MEMMAN_API_FreeElementP(AsmMemoryPool, p_instances_allocator,(void*)new_fsm); 
			*pHandle = NULL;
			ASM_LOG_FATAL_0("Error encountered while trying to set initial state to new FSM instance");
		} 
		else 
		{
			def->instances_count++;
		} 
	}
	
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		/* set the handle */
		*pHandle = (ASM_FSM_INSTANCE_HANDLE)new_fsm; 
	}

	return stat;  
}



/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_GetState(ASM_FSM_INSTANCE_HANDLE fsm_h,
							   uint16_t *pState)
{
	SYSTEM_STATUS	stat = ASM_COMMON_STATUS_OK;
    FSM_T	fsm	= (FSM_T)fsm_h;
	FSM_DEFINITION* def = NULL;

/*	DIAG_DECLARE_FUNCTION("ASM_FSM_GetState");
*/
	if (NULL == fsm_h) 
	{
		_fsm_error(par_err); 
		stat = ASM_COMMON_STATUS_FAILURE;
	}
/*
	if (SYSTEM_STATUS_IS_OK(stat))  
	  if (fsm->in_action)
		stat = ASM_COMMON_STATUS_FAILURE;
*/
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);
	}

	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		*pState = fsm->state_offset + def->min_state;
	}

    return stat;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_Input(ASM_FSM_INSTANCE_HANDLE fsm_h,
							uint16_t input)
{
    FSM_DEFINITION* def = NULL;
    FSM_T fsm = (FSM_T)fsm_h; 
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_FSM_Input");

	if (fsm == NULL) 
	{
		_fsm_error(par_err);
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	/* check user is not calling this function from within an action function */ 
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		if (fsm->in_action) 
		{
			_fsm_error(act_err);
			/* stat = ASM_COMMON_STATUS_FAILURE; */
			/* in release mode, we will recover by: */
			return ASM_FSM_SetNextInput(fsm_h,input);
		}
	}
	  
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);
	}
	
	
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		if ((input > def->max_input) || (input < def->min_input)) 
		{
			_fsm_error(par_err);  
			stat = ASM_COMMON_STATUS_FAILURE;
		}
	} 

	if  (SYSTEM_STATUS_IS_OK(stat)) 
	{
		if (!fsm->input_available) 
		{
			fsm->input_available = true;
			fsm->input_offset = input - def->min_input;
		}
		else 
		{ 
			stat = ASM_COMMON_STATUS_FAILURE; /* this sould not happen */  		 
			ASM_LOG_FATAL_0("Internal FSM error");
		}
	}
	 
	/* run FSM while there is input available */
	while (SYSTEM_STATUS_IS_OK(stat) && (true == fsm->input_available)) 
	{
		stat = ASM_FSMRun(fsm_h); 
	} 

    return stat;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_FSMRun(ASM_FSM_INSTANCE_HANDLE fsm_h) 
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    FSM_TRANS   *pTrans;
    uint16_t     offset;
    FSM_T       fsm = (FSM_T)fsm_h;
    ASM_FSM_ENTRY   cb_entry;
	FSM_DEFINITION* def = NULL;


	DIAG_DECLARE_FUNCTION("FSM_Run");

    /* in any case reset input available flag */ 	
    fsm->input_available = false;


	def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);

	/* calculate offset in states table -> from old state (state_offset) & input */
	offset = (fsm->state_offset * def->num_inputs) + fsm->input_offset; 

	/* set a pointer to the table's entry */
	pTrans = def->table + offset;

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
	ASM_LOG_LOW_REPORT_1("--------- [%s] ---------",(char *)fsm->name);					 

	ASM_LOG_LOW_REPORT_1("state:     %s",TraceState(fsm, fsm->state_offset));

	ASM_LOG_LOW_REPORT_1("input:     %s",TraceInput(fsm, (uint16_t)(fsm->input_offset + def->min_input)));

	ASM_LOG_LOW_REPORT_1("new state: %s",TraceState(fsm, pTrans->new_state));	   
#endif

	/* L.R. */
	if( ASM_FSM_ILLEGAL_STATE == pTrans->new_state ) 
	{
		ASM_LOG_LOW_REPORT_0("^__ Attention: Undefined fsm_entry !!!"); 
	}

    /* Setup the callback if any */
	if (fsm->init.callback != NULL) {
		cb_entry.state	= fsm->state_offset + def->min_state;
		cb_entry.input = fsm->input_offset + def->min_input;
		cb_entry.new_state = pTrans->new_state + def->min_state;
	}

	/* If there is a real new state, set it */
	if (pTrans->new_state != ASM_FSM_ILLEGAL_STATE) 
	{
		/* set the state_offset + initialize timeout if needed */
		stat = FSMSetState((ASM_FSM_INSTANCE_HANDLE)fsm, pTrans->new_state);

		if (SYSTEM_STATUS_IS_OK(stat)) 
		{ 
			fsm->in_action = true;

			/* Carry out action */
			if (pTrans->action)
			{
				(*pTrans->action)(fsm->init.data);
			}
		  
			/* Call the callback if any */
			if (fsm->init.callback != NULL)
			{
				fsm->init.callback (fsm->init.data, &cb_entry);/*lint !e645 the cb_entry should be always initialized few lines before if the callback is not null*/
			}
		  
			fsm->in_action = false;
		}
	}
	
	return stat; 
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_SetNextInput(ASM_FSM_INSTANCE_HANDLE fsm_h,
								   uint16_t input) 
{
    FSM_DEFINITION* def = NULL; 
    FSM_T fsm = (FSM_T)fsm_h; 
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_FSM_SetNextInput");

	if (NULL == fsm_h) 
	{ 
		_fsm_error(par_err);
		stat = ASM_COMMON_STATUS_FAILURE;
	}
    
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);
	}
	
	
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		if ((input > def->max_input) || (input < def->min_input))
		{

#if ((defined(DIAG_DEBUG) || defined(__DIAG_DEBUG) ))
			ASM_LOG_ERROR_4("Severe error encountered. fsm->name=%s, input=%d, def->max_input=%d, def->min_input=%d",
				(char *)fsm->name,input,def->max_input,def->min_input);													
#endif
			_fsm_error(par_err);  
			stat = ASM_COMMON_STATUS_FAILURE; 
		}
	} 


	/* check if not executing action function */
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		if (fsm->in_action == false) 
		{ 
			_fsm_error(act2_err);
			/*stat = ASM_COMMON_STATUS_FAILURE;*/

			/* in release mode, we recover by: */
			return ASM_FSM_Input(fsm_h,input);
		}
		else 
		{
			/* set the input */
			fsm->input_available = true;
			fsm->input_offset = input - def->min_input;
		}
	}	
    	    	  		 	  
    return stat; 
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_ClearNextInput(ASM_FSM_INSTANCE_HANDLE fsm_h) 
{
  SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
  FSM_T fsm = (FSM_T)fsm_h; 

/*  DIAG_DECLARE_FUNCTION("ASM_FSM_ClearNextInput");
*/
	if (NULL == fsm) 
	{    
		_fsm_error(par_err);
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	/* reset input */
	if (SYSTEM_STATUS_IS_OK(stat))
	{
		fsm->input_available = false;
	}

	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_DestroyInstance(ASM_FSM_INSTANCE_HANDLE fsm_h)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	FSM_DEFINITION* def = NULL;
	FSM_T fsm = (FSM_T)fsm_h;

	DIAG_DECLARE_FUNCTION("ASM_FSM_DestroyInstance");

	/* Check for parameter errors. */
	if (fsm == NULL)
	{
		_fsm_error(par_err);
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	if (SYSTEM_STATUS_IS_OK(stat)) 
	{ 
		/* get the definition */
		def = (FSM_DEFINITION*)(fsm->init.fsm_definition_handle);
		/* decrease instances count of this definition */
		if (def->instances_count > 0u) 
		{ 		
			def->instances_count--; 
		}
		else 
		{
		    ASM_LOG_ERROR_0("Something bad has happened. FSM instances count is zero (0) when trying to destroy an instance"); 

			stat = ASM_COMMON_STATUS_FAILURE;
		}
	}
	  
	/* free the instance */ 
	if (SYSTEM_STATUS_IS_OK(stat))
	{ 	 
		/* free the instance */ 
		(void)MEMMAN_API_FreeElementP(AsmMemoryPool, p_instances_allocator,(void*)fsm); 	   	
	}

	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_Reset(ASM_FSM_INSTANCE_HANDLE fsm_h) 
{ 
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	FSM_T fsm = (FSM_T)fsm_h;
		
	DIAG_DECLARE_FUNCTION("ASM_FSM_Reset");

    /* Check for parameter errors. */
	if (fsm == NULL)
	{
		_fsm_error(par_err);
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	/* set the machine to initial state */
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{ 
		stat = FSMSetState(fsm_h,fsm->init.init_state);
	}

	return stat;
} 

/*===========================================================================*/
SYSTEM_STATUS ASM_FSM_SetState(ASM_FSM_INSTANCE_HANDLE fsm_h,uint16_t state) 
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	FSM_T fsm = (FSM_T)fsm_h;
	 
	/*DIAG_DECLARE_FUNCTION("ASM_FSM_SetState");*/
 
    /* Check for parameter errors. */
	if (fsm == NULL) 
	{ 
		_fsm_error(par_err); 
		stat = ASM_COMMON_STATUS_FAILURE;
	}

	/* set the machine to initial state */
	if (SYSTEM_STATUS_IS_OK(stat)) 
	{
		stat = FSMSetState(fsm_h,state);
	}

	return stat;
}
				
/*---------------------------------------------------------------------------*/
static void _fsm_error(const int8_t *msg)
/*!<
  \Description: Print error message on STDERR
  \Parameters:
      \- msg : String to print
  \Returns: nothing
\*---------------------------------------------------------------------------*/
{
	DIAG_DECLARE_FUNCTION("_fsm_error");

	ASM_LOG_ERROR_1("%s!\n", (char *)msg);

    /* then exit the program */
    ASM_LOG_FATAL_0("_fsm_error" );
}

