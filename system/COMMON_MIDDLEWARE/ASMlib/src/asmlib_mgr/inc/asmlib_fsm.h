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


/** 
* ASM
* 
* ASM FSM module Header File. Darwin revision
* 
*/

/* It is user's reponsibility to make sure states enumerators are defined with no gaps,
   e.g. 
	 rigth way:  
	   enum STATES { 
	     STATE_A,    --> defaulted to 0	 
		 STATE_B,	 --> defaulted to 1 
		 STATE_C     --> defaulted to 2
	   } MyStates;  
	 wrong way: 
	   enum STATES { 
		  STATE_A = 0,      
		  STATE_B = 2,	 --> gap here - 1 is missing
		  STATE_C = 3
       } MyStates;	        
*/ 


#ifndef _ASMLIB_FSM_H_
#define _ASMLIB_FSM_H_

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/*typedef  uint32_t FSM_HANDLE;*/

#define ASMLIB_FSM_ILLEGAL_STATE	((uint16_t)0xFFFFu)
#define ASMLIB_FSM_ALL_STATES		(uint16_t)0xFFFE


#define ASMLIB_FSM_MAX_INSTANCE_NAME_LEN (30u)




/* Use this macro for make array of ASMLIB_FSM_ENTRY. */
/*lint -e960 order of evaluation is not important, and this is a common pattern of fsm */
#define	ASMLIB_FSM_E(w,x,y,z) {(uint16_t)w,(uint16_t)x,(uint16_t)y,z,#w,#x}
/*lint +e960 order of evaluation is not important, and this is a common pattern of fsm  */

#define ASMLIB_FSM_ILLEGAL_DEFINITION 0

/* illegal instace handle value */
#define ASMLIB_FSM_ILLEGAL_INSTANCE_HANDLE NULL


#define NELEMENTS(a) (sizeof(a)/sizeof(*(a)))

/* fsm definition handle */
typedef void* ASMLIB_FSM_DEFINITION_HANDLE; 

/* handle to FSM instance */
typedef void* ASMLIB_FSM_INSTANCE_HANDLE;

/* typedef for action function */ 
typedef void (*ASMLIB_FSM_ACTION) (void* pParam);


typedef struct _fsm_entry 
{
	uint16_t state;				/* state to which this transition belongs or ASMLIB_FSM_ALL_STATES */
	uint16_t input;				/* input on which the transition works */
	uint16_t new_state;			/* new state */
    ASMLIB_FSM_ACTION action;      /* action on this transition */
	char	*state_str;			/* to support trace */
	char	*input_str;			/* to support trace */
}ASMLIB_FSM_ENTRY;

/*
	This structure is used to define timeouts. FSM uses it to detect when the state machine
	gets "stuck" in a state for longer than it should.
*/

typedef struct _fsm_timeout 
{
	uint16_t state;				/* state at which we wish to start a timeout timer */
	uint32_t milli;				/* the number of milli for the timeout */
	uint16_t input;				/* the input to generate if the timeout expires */
} ASMLIB_FSM_TIMEOUT;

/* FSM definition info structure */
typedef struct _fsm_definition_info 
{
    ASMLIB_FSM_ENTRY* entries;                    /* must be static during definition's life time */ 											  
    uint16_t num_entries;				   
    ASMLIB_FSM_TIMEOUT* timeouts;				   /* must be static during definition's life time */ 
    uint16_t num_timeouts;
} ASMLIB_FSM_DEFINITION_INFO; 


typedef void (*ASMLIB_FSM_TRANS_CB)			   /* callback function that is called after transition */
(
	void		*data,					   /* user's pointed data supplied in ASMLIB_FSM_INIT struct */
	ASMLIB_FSM_ENTRY	const *entry
);

typedef void (*FSM_TIMEOUT_CB)			   /* callback function that is called when timeout */ 
(
    void    *data,						   /* user's pointed data supplied in ASMLIB_FSM_INIT struct */
    uint16_t input
);

/* specific FSM instance associated data */ 
typedef struct _fsm_init {
	ASMLIB_FSM_DEFINITION_HANDLE fsm_definition_handle;/* FSM definition to construct instance from */
												 /* used by tracing */
	void			*data;						 /* any user data, that is sent to the 
													user after actions and timeouts */
	uint16_t init_state;						 /*initial state to be set for the machine */

	ASMLIB_FSM_TRANS_CB  callback;					 /* called on transition */
	FSM_TIMEOUT_CB  timeout_callback;			 /* called on timeout */
} ASMLIB_FSM_INIT;

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_Init(MEMMAN_API_MemoryPoolHandle* phMemoryPool);

/*!<
  \Description: Initializes the FSM module
  \Returns:
  \See also:
	  ASMLIB_FSM_Term
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_Term(void);

/*!<
  \Description: Terminates the FSM module
  \Returns:
\*===========================================================================*/



/*===========================================================================*/
 
SYSTEM_STATUS  ASMLIB_FSM_CreateDefinition(const ASMLIB_FSM_DEFINITION_INFO* pFSM_definition_info,
										ASMLIB_FSM_DEFINITION_HANDLE* pHandle); 
/*!<
  \Description: Creates a FSM definition
  \Parameters: 
      \in  pFSM_definition_info           definition info structure
	  \out pHandle						  handle to created definition
  \Returns:
  \See also:
	  ASMLIB_FSM_DestroyDefinition
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_DestroyDefinition(ASMLIB_FSM_DEFINITION_HANDLE fsm_def_handle); 
/*!<
  \Description:  Destroys a FSM definition
  \Parameters:
      \in  fsm_def_handle                  handle to FSM definition to be destroyed
  \Returns: 
  \See also:
	  ASMLIB_FSM_CreateDefinition
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_CreateInstance(const ASMLIB_FSM_INIT *pInit,						   						 
									 ASMLIB_FSM_INSTANCE_HANDLE *pHandle);
/*!<
  \Description:  initalizes a new FSM instance.
				
  \Parameters:   
      \in   pInit          initialization data 
	  \out  pHandle        handle to the created instance
  \Returns:
  \See also:
	  ASMLIB_FSM_DestroyInstance
  \Remarks:
	-	When there is no more use in the instance, 
		ASMLIB_FSM_DestroyInstance should be call to free allocated resources.
	-   First machine running state is the minimum enum value supplied in pInit-> entries 
		To an alternative initial state use ASMLIB_FSM_SetState
	-	To set a name to the created instance Use ASMLIB_FSM_SetName
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_DestroyInstance(ASMLIB_FSM_INSTANCE_HANDLE fsm_h);
/*!<
  \Description: Destroys a FSM instance, that was previously initialized using ASMLIB_FSM_CreateInstance()
  \Parameters:
      \in fsm_h            FSM instance handle to be destroyed
  \Returns:  
  \See also:	
	  ASMLIB_FSM_CreateInstance
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_GetState(ASMLIB_FSM_INSTANCE_HANDLE fsm_h,uint16_t *pState);
/*!<
  \Description: Retrieve the current state of the FSM
  \Parameters:
      \in  fsm_h         handle to FSM instance
      \out pState        state of FSM instance
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_SetName(ASMLIB_FSM_INSTANCE_HANDLE fsm_h,
						  const int8_t *name);
/*!<
  \Description:  Sets a name to be associated with FSM instance 
  \Parameters:
      \fsm_               handle to FSM instance 
      \name               string to be set as name.
						  truncated to ASMLIB_FSM_MAX_INSTANCE_NAME_LEN chars if needed
  \Returns: 
\*===========================================================================*/



/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_Input(ASMLIB_FSM_INSTANCE_HANDLE fsm_h,uint16_t input);
/*!<
  \Description: Injects an INPUT into the FSM.	
  \Parameters:
      \in fsm_h          FSM instance handle
      \in input          the input that is injected
  \Returns:
  \See also: 
	ASMLIB_FSM_SetNextInput
  \Remarks: 
  -	Caller should not call this function 
	from within an action function, otherwise input won't be injected and
	ASM_COMMON_STATUS_FAILURE is returned. 			
\*===========================================================================*/


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_SetNextInput(ASMLIB_FSM_INSTANCE_HANDLE fsm_h,
								   uint16_t input); 
/*!<
  \Description: Injects input to a FSM instance , while action function is in progress.								
  \Parameters:
      \in fsm_h          FSM instance handle
      \in input          the input that is injected
  \Returns:
   \See also: 
	  ASMLIB_FSM_Input(),ASMLIB_FSM_ClearNextInput()
   \Remarks:
   -	If the FSM instance is not busy on transition (action function is not performed)
		than error is returned. 
   -	If the FSM is currently busy on transition the input will be injected 
		immediately after the transition is concluded (i.e. action function returns).
   -	If a previous call to ASMLIB_FSM_SetNextInput has not been processed yet ( two 
		calls are made from the same action function) the later call will override the 
		previous one.
\*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_ClearNextInput(ASMLIB_FSM_INSTANCE_HANDLE fsm_h);
				
/*!<
  \Description: Allows the user to change his mind about previous call to ASMLIB_FSM_SetNextInput
                assuming it has not been processed it. 
				(That is, both ASMLIB_FSM_SetNextInput,ASMLIB_FSM_ClearNextInput should be called from within
				the same action function for the later to have effect.

  \Parameters:
      \in fsm_h          FSM instance handle
      \in input          the input that is injected
  \Returns:
  \See also: ASMLIB_FSM_SetNextInput()
\*===========================================================================*/



/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_Reset(ASMLIB_FSM_INSTANCE_HANDLE fsm_h);
				
/*!<
  \Description:	Reset the machine to initial state
				initial state - as sent in FSM_INIT struct on initialization of instace

  \Parameters:
      \in fsm_h          FSM instance handle

  \Returns:
\*===========================================================================*/



/*===========================================================================*/
SYSTEM_STATUS ASMLIB_FSM_SetState(ASMLIB_FSM_INSTANCE_HANDLE fsm_h,uint16_t state);
				
/*!<
  \Description:	Move the machine to certain state						

  \Parameters:
      \in fsm_h          FSM instance handle
	  \in state - the state to move the instance to

  \Returns:
\*===========================================================================*/





#endif  /* _ASMLIB_FSM_H_ */

