/*-----------------8/31/2006 1:21PM-----------------
 * Pairs section, struct definition + initialized array.
 * if you have more then 1 parameter to mach by please
 * use the format: "param;param"
 * --------------------------------------------------*/
#define P_NAME_LEN        128
#define P_HELP_LEN        256
#define P_MATCH_STR_LEN   128

typedef struct Pair
{
   signed       MileStone_Start;
   signed       MileStone_End;
   char         Pair_Name          [P_NAME_LEN];
   char         Pair_Help          [P_HELP_LEN];
   char         Match_By_Params_Ids[P_MATCH_STR_LEN];
};

struct Pair PairList[] =
{

	{INIT_MDI__MESSAGE_LEVEL_d,
	 TERMINATE_MDI__,
	 "MDI Init/Terminate", 
	 "",
	 NULL},

	{ADD_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d,
	 REMOVE_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d,
	 "Add/Remove ECM Stream",
	 "Add ECM Stream - Before record start, or in playback start; Remove - in record/playback stop",
	 "CONTEXT_HANDLE;OPERATION;CA_PID"},

	{ADD_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d,
	 REMOVE_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d,
	 "Coupling/Decoupling an Elementary Stream with/from an ECM stream",
	 "Coupling - Before record start, or in playback start; Decoupling - in record/playback stop",
	 "CONTEXT_HANDLE;OPERATION;CA_PID;ES_PID"},	

	{START_RECORD__DIRECTORY_HANDLE_s_PIPE_d_APPEND_OFFSET_s_CONTEXT_HANDLE_x,
	 STOP_RECORD__CONTEXT_HANDLE_x,
	 "Start/Stop Recording",
	 "Start/Stop Recording",
	 "CONTEXT_HANDLE"},	/* CONTEXT_HANDLE is an output param of the first function and an input param of the second */
	
	{START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x,
	 STOP_PLAYBACK__CONTEXT_HANDLE_x,
	 "Start/Stop Playback",
	 "Start/Stop Playback",
	 "CONTEXT_HANDLE"},	/* CONTEXT_HANDLE is an output param of the first function and an input param of the second */
	 
	{START_PECM_CONVERSION__DIRECTORY_HANDLE_s_CONTEXT_HANDLE_x,
	 STOP_PECM_CONVERSION__CONTEXT_HANDLE_x,
	 "Start/Stop PECM conversion",
	 "Start/Stop PECM conversion",
	 "CONTEXT_HANDLE"},	/* CONTEXT_HANDLE is an output param of the first function and an input param of the second */
	 
	{SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s,
     PMT_NOTIFY__CONTEXT_HANDLE_x_PIPE_d,
	 "Save/Get PMT",
	 "Save - during record, Get - during playback",
	 "CONTEXT_HANDLE"},
	 
};

/*-----------------8/31/2006 6:30PM-----------------
 * Error messages section, describes error codes and meaning
 * (multiple error code for a milestone).
 * --------------------------------------------------*/
#define E_DESCRIPTION_LEN 256

typedef struct Milestones_Error
{
   signed        MileStone_Name;
   unsigned int  Error_Code;
   char          Error_Help[E_DESCRIPTION_LEN];
};

struct Milestones_Error MS_Errors[] =
{
  {INIT_MDI__MESSAGE_LEVEL_d, 0, "MDI Init success"},
  {INIT_MDI__MESSAGE_LEVEL_d, 1, "MDI Init failed"},

  {TERMINATE_MDI__, 0, "MDI Terminate success"},
  {TERMINATE_MDI__, 1, "MDI Terminate failed"},
  
  {ADD_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d, 0, "Add CA Component success"},
  {ADD_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d, 1, "Add CA Component failed"},
  
  {REMOVE_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d, 0, "Remove CA Component success"},
  {REMOVE_CA_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_CA_PID_d, 1, "Remove CA Component failed"},

  {ADD_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d, 0, "Add Stream Component success"},
  {ADD_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d, 1, "Add Stream Component failed"},

  {REMOVE_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d, 0, "Remove Stream Component success"},
  {REMOVE_STREAM_COMPONENT__CONTEXT_HANDLE_x_OPERATION_d_ES_PID_d_CA_PID_d, 1, "Remove Stream Component failed"},

  {REQUEST_CA_HANDLE__PIPE_d_OPERATION_d_CA_PID_d, 0, "Request CA Handle success"},
  {REQUEST_CA_HANDLE__PIPE_d_OPERATION_d_CA_PID_d, 1, "Request CA Handle failed"},

  {STORE_CONTROL_PACKET__CONTEXT_HANDLE_x_CA_PID_d_ECM_POLARITY_d, 0, "Store CP success"},
  {STORE_CONTROL_PACKET__CONTEXT_HANDLE_x_CA_PID_d_ECM_POLARITY_d, 1, "Store CP failed"},

  {START_RECORD__DIRECTORY_HANDLE_s_PIPE_d_APPEND_OFFSET_s_CONTEXT_HANDLE_x, 0, "Start Record success"},
  {START_RECORD__DIRECTORY_HANDLE_s_PIPE_d_APPEND_OFFSET_s_CONTEXT_HANDLE_x, 1, "Start Record failed"},

  {STOP_RECORD__CONTEXT_HANDLE_x, 0, "Stop record success"},
  {STOP_RECORD__CONTEXT_HANDLE_x, 1, "Stop record failed"},

  {START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x, 0, "Start Playback success"},
  {START_PLAYBACK__DIRECTORY_HANDLE_s_PIPE_d_CONTEXT_HANDLE_x, 1, "Start Playback failed"},

  {STOP_PLAYBACK__CONTEXT_HANDLE_x, 0, "Stop Playback success"},
  {STOP_PLAYBACK__CONTEXT_HANDLE_x, 1, "Stop Playback failed"},

  {SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s, 0, "Save PMT success"},
  {SAVE_PMT__CONTEXT_HANDLE_x_DATA_LENGTH_d_START_PACKET_s, 1, "Save PMT failed"},

  {PMT_NOTIFY__CONTEXT_HANDLE_x_PIPE_d, 0, "PMT Notify success"},
  {PMT_NOTIFY__CONTEXT_HANDLE_x_PIPE_d, 1, "PMT Notify failed"},

  {START_PECM_CONVERSION__DIRECTORY_HANDLE_s_CONTEXT_HANDLE_x, 0, "Start PECM Conversion success"},
  {START_PECM_CONVERSION__DIRECTORY_HANDLE_s_CONTEXT_HANDLE_x, 1, "Start PECM Conversion failed"},

  {STOP_PECM_CONVERSION__CONTEXT_HANDLE_x, 0, "Stop PECM Conversion success"},
  {STOP_PECM_CONVERSION__CONTEXT_HANDLE_x, 1, "Stop PECM Conversion failed"},

  {TIME_TO_PACKET_BY_DIRECTORY__DIRECTORY_HANDLE_s_TIME_OFFSET_s_FROM_d,  0, "Time2Packet by Directory success"},
  {TIME_TO_PACKET_BY_DIRECTORY__DIRECTORY_HANDLE_s_TIME_OFFSET_s_FROM_d,  1, "Time2Packet by Directory failed"},

  {TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d,  0, "Time2Packet by Content success"},
  {TIME_TO_PACKET_BY_CONTEXT__CONTEXT_HANDLE_x_TIME_OFFSET_s_FROM_d,  1, "Time2Packet by Content failed"},

  {CUT_REVIEW_BUFFER__DIRECTORY_HANDLE_s_PACKET_OFFSET_s, 0, "Cut Review Buffer success"},
  {CUT_REVIEW_BUFFER__DIRECTORY_HANDLE_s_PACKET_OFFSET_s, 1, "Cut Review Buffer failed"},

  {DIVIDE_REVIEW_BUFFER__SOURCE_DIRECTORY_s_DEST_DIRECTORY_s_PACKET_OFFSET_s, 0, "Divide Review Buffer success"},
  {DIVIDE_REVIEW_BUFFER__SOURCE_DIRECTORY_s_DEST_DIRECTORY_s_PACKET_OFFSET_s, 1, "Divide Review Buffer failed"},

  {RESET_TIME_BASE__DIRECTORY_HANDLE_s, 0, "Reset Time Base success"},
  {RESET_TIME_BASE__DIRECTORY_HANDLE_s, 1, "Reset Time Base failed"},

  {SET_SPEED__CONTEXT_HANDLE_x_SPEED_d, 0, "Set Speed success"},
  {SET_SPEED__CONTEXT_HANDLE_x_SPEED_d, 1, "Set Speed failed"},

  {GET_DURATION__DIRECTORY_HANDLE_s, 0, "Get Duration success"},
  {GET_DURATION__DIRECTORY_HANDLE_s, 1, "Get Duration failed"},

  {REQUEST_RANGE__CONTEXT_HANDLE_x_START_PACKET_s_END_PACKET_s, 0, "Request Range success"},
  {REQUEST_RANGE__CONTEXT_HANDLE_x_START_PACKET_s_END_PACKET_s, 1, "Request Range failed"},

  {KEY_PREPARED__VERIFIER_HANDLE_x_PACKET_s_CA_PID_d_CW_STATUS_d, 0, "Key Prepared success"},
  {KEY_PREPARED__VERIFIER_HANDLE_x_PACKET_s_CA_PID_d_CW_STATUS_d, 1, "Key Prepared failed"}
  
};
