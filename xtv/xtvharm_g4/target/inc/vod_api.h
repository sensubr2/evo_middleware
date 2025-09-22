#ifndef H_VOD_API
#define H_VOD_API
/*******************************************************************
*	Filename:	vod_api.h
*	Version:	0.7
*	Description: This is an external API for using the VOD Manager
*	Author:		Oren Yair	
*	Read document N3-T059 for reference.
********************************************************************/


/*******************************************************************
*	Constant definitions.
********************************************************************/
#define NDS_IPTV_MAX_DESCRIPTORS_BUF_LENGTH  512/* Maximum length of descriptors
										  This is only for constant allocation, if size is greater
										  than this, the verifier will use addiotional buffers */
#define NDS_IPTV_MAX_NUM_OF_ENTRIES	10 /* Max number of registred function in table
										  This is only for constant allocation, if size is greater
										  than this, the verifier will use addiotional buffers */
#define TEMP_X_CONNECTION			80000000 /*This value will be used when can not generate x_connection*/
#define TEMP_SESSION_ID				0	/*This value will be used when can not generate unique session id
										  If this value is being used than no other sessions can be created*/

#define NDS_POS_NO_CHANGE             0xFFFFFFFF
#define NDS_POS_BEFORE_PRIMARY_ASSETS 0x80000000
#define NDS_POS_AFTER_PRIMARY_ASSETS  0x7FFFFFFF

#define PREPARE_PLAY_POSITION 0
#define SET_PLAY_POSITION     1

#define NDS_SPEED_NO_CHANGE   (-1)

#define STATUS_NO_FREE_CONTEXT 2
		
#define CAPRJ_MAX_VOD_CONTEXTS 20
		
/* OECM Reception Statuses */
#define NDS_IPTV_STATUS_OK                                           0x00
#define NDS_IPTV_STATUS_ERR_INVALID_TICKET_SIGNATURE                 0x01
#define NDS_IPTV_STATUS_ERR_CARD_PURCHASE_NOT_VALIDATED              0x02
#define NDS_IPTV_STATUS_ERR_NDS_HEADEND_PURCHASE_NOT_VALIDATED       0x03
#define NDS_IPTV_STATUS_ERR_NON_NDS_HEADEND_PURCHASE_NOT_VALIDATED   0x04
#define NDS_IPTV_STATUS_ERR_PAS_INTERNAL_ERROR                       0x05
#define NDS_IPTV_STATUS_ERR_PARSE_PROBLEM                            0x06
#define NDS_IPTV_STATUS_ERR_INVALID_SIGNATURE                        0x07
#define NDS_IPTV_STATUS_ERR_FAIL_TO_GET_METADATA                     0x08
#define NDS_IPTV_STATUS_ERR_NO_OECMS_FOR_RECEIVED_ASSET_ID           0x09

/* types for registered functions */
enum {NDS_IPTV_SESSION_STATUS = 0, NDS_IPTV_POSITION_STATUS = 1};
/* types of session */
enum {NDS_IPTV_PULL_VOD = 0, NDS_IPTV_PDL = 1 };
/* types of configuration actions*/
enum {NDS_IPTV_SET_CFG_PARAM = 0, NDS_IPTV_APPEND_CFG_PARAM = 1, NDS_IPTV_RESET_CFG_PARAM = 2 };
/* HTTP method */
enum {NDS_IPTV_GET = 0, NDS_IPTV_POST = 1};

/*******************************************************************
*	Data Structures.
********************************************************************/

/* holds the registered function. See the defined enum for available types*/
typedef struct
{
	int type;
	void *func;
}NOTIFY_FUNCTION_ENTRY;

/* struct for session status notify function */
typedef struct
{
	int type;
	void (*func)(unsigned long	session_context_handle,
				  unsigned int	status,
				  void			*client_info);
}NOTIFY_FUNCTION_ENTRY_0;

typedef struct
{
	int type;
	void (*func)(unsigned long	session_context_handle, 
					int			jump_report_pos, 
					int			stat,
					void		*client_info);
}NOTIFY_FUNCTION_ENTRY_1;

/* holds all the entries of the registered functions.*/
typedef struct
{
	unsigned int num_of_entries;
	NOTIFY_FUNCTION_ENTRY entry[NDS_IPTV_MAX_NUM_OF_ENTRIES];
}NOTIFY_FUNCTION_TABLE;

/* holds the descriptors which are passed to configure the session.*/
typedef struct
{
	unsigned char tag;
	unsigned char length;
	unsigned char content[NDS_IPTV_MAX_DESCRIPTORS_BUF_LENGTH];
}DESCRIPTOR;


/*******************************************************************
*	API functions
********************************************************************/

/*******************************************************************
*	NDS_IPTV_SetSessionConfig
*	Called By: Native Component
*	Description:This function will be called by the native component to start the VOD session.  
*				The Verifier will start to process the session and when the process finishes the Verifier
*				will call the function NDS_IPTV_NotifySessionStatus that is registered in the session context
*				(defined in the notify_functions_table).
*	In Parameter:
*		application_id_descriptor - supplies information regarding the application who initiated this function.	
*		session_id_descriptor - supplies a unique session ID to define a unique configuration for this session.
*		session_specific_descriptors - supplies the information for the configuration.
*		session_specific_descriptors_length - length of session_specific_descriptors
*		action - action for the configuration.
*	Out Parameter:
*		None.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int NDS_IPTV_SetSessionConfig(unsigned char	*application_id_descriptor,
							  unsigned char	*session_id_descriptor,
							  unsigned char	*session_specific_descriptors,
							  unsigned int	session_specific_descriptors_length,
							  unsigned int	action);

/*******************************************************************
*	NDS_IPTV_OpenSessionContext
*	Called By: Native Component
*	Description:A native component calls this function to create a new context for the session. 
*	In Parameter:
*		None.
*	Out Parameter:
*		session_context_handle - Handle to a specific VOD context.  If the value is NULL, 
*		it means that the Verifier could not allocate a new context, probably due to many other open contexts.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int NDS_IPTV_OpenSessionContext(unsigned long* session_context_handle);

/*******************************************************************
*	NDS_IPTV_SetContextParams
*	Called By: Native Component
*	Description:A native component calls this function to set the context parameters. 
*	In Parameter:
*		session_context_handle - Handle to a specific VOD context.
*		type - Defines the type of the session.
*		notify_function_table - Points to the Native Component’s callback functions table, 
*								which the Verifier will use to call for events notifications.  
*								If the value is NULL then the Verifier will not notify the 
*								Native Component on any event.
*	Out Parameter:
*		None.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int NDS_IPTV_SetContextParams(unsigned long			session_context_handle,
							  unsigned int			type,
							  NOTIFY_FUNCTION_TABLE *notify_function_table);


/*******************************************************************
*	NDS_IPTV_CreateCaSessionToken
*	Called By: Native Component
*	Description:A native component calls this function to set the context parameters. 
*	In Parameter:
*		application_id_descriptor - supplies information regarding the application who initiated this function.	
*		session_id_descriptor - NULL value means that there will not be a connection to a certain session configuration.
*		input_descriptors - Input parameters to create the token.
*		input_descriptors_length - The length of input_descriptors.
*	Out Parameter:
*		output_descriptors - Holds the token that was created. 
*		output_descriptors_length - The length of output_descriptors.   Equals to 0 if the token was not created.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int NDS_IPTV_CreateCaSessionToken(unsigned char	*application_id_descriptor,
								  unsigned char	*session_id_descriptor,
								  unsigned char	*input_descriptors,
								  unsigned int	input_descriptors_length,
								  unsigned char	*output_descriptors,
								  unsigned int	*output_descriptors_length);

/*******************************************************************
*	NDS_IPTV_StartSession
*	Called By: Native Component
*	Description:This function will be called by the native component to start the VOD session.  
*				The Verifier will start to process the session and when the process finishes the Verifier
*				will call the function NDS_IPTV_NotifySessionStatus that is registered in the session context
*				(defined in the notify_functions_table).
*	In Parameter:
*		application_id_descriptor - supplies information regarding the application who initiated this function.	
*		x_connection - Uses to identify the hardware pipe associated with a VOD session.
*		session_context_handle - Handle to a specific VOD context.  If the value is NULL, 
*		session_id_descriptor - supplies a unique session ID to define a unique configuration for this session.
*		session_specific_descriptors - supplies the information for the configuration.
*		session_specific_descriptors_length - length of session_specific_descriptors
*		client_info - information supplied by the client to be returned by the NDS_IPTV_SessionStatusNotify function.
*	Out Parameter:
*		None.
*	Return Values:
*		STATUS_OK - on success.
*		STATUS_FAIL - on failure.
********************************************************************/
int NDS_IPTV_StartSession(unsigned char *application_id_descriptor,
						  unsigned long x_connection,
						  unsigned long session_context_handle,
						  unsigned char *session_id_descriptor,
						  unsigned char	*session_specific_descriptors,
						  unsigned int	session_specific_descriptors_length,
						  void			*client_info);

/*******************************************************************
*	NDS_IPTV_SessionStatusNotify
*	Called By: Verifier
*	Description: Notification of the Verifier for the NDS_IPTV_StartSession.
*	In Parameter:
*		context_handle - Unique handle of metadata context.
*		status - The status of the session.
*		client_info - the pointer that was given in NDS_IPTV_StartSession.
*	Out Parameter:
*		None.
*	Return Values:
*		None.
********************************************************************/
void NDS_IPTV_SessionStatusNotify(unsigned long	session_context_handle,
								  unsigned int	status,
								  void			*client_info);

/*******************************************************************
*	NDS_IPTV_StopSession
*	Called By: Native Component
*	Description:A native component calls this function to stop the session.
*	In Parameter:
*		session_context_handle - Handle to a specific VOD context. 
*	Out Parameter:
*		None.
*	Return Values:
*		None.
********************************************************************/
int NDS_IPTV_StopSession(unsigned long session_context_handle);

/*******************************************************************
*	NDS_IPTV_CloseSessionContext
*	Called By: Native Component
*	Description:A native component calls this function to release the context for the progressive download session.   
*				All resources associated with this context will be freed.
*	In Parameter:
*		session_context_handle - Handle to a specific VOD context. 
*	Out Parameter:
*		None.
*	Return Values:
*		None.
********************************************************************/
int NDS_IPTV_CloseSessionContext(unsigned long session_context_handle);


#endif /*H_VOD_API*/
	
