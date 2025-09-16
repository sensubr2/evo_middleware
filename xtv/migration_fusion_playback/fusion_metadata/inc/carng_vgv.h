#ifndef WINDOWS_SIMULATOR_SUPPORT
//#include <mcm_mediaconn.h>
//#include <mdm_resource.h>
#endif

#ifndef CARNG_H
#define CARNG_H

typedef NDS_ULONG CARNG_HANDLE;
typedef NDS_ULONG CARNG_STATUS;

typedef struct _CARNG_PID_INFO
{
	NDS_ULONG			pid;
	NDS_ULONG			ecm_pid;
	NDS_ULONG			stream_action;
	NDS_ULONG			state;
}CARNG_PID_INFO;


#define CARNG_INVALID_HANDLE	(CARNG_HANDLE)(0)
#define CARNG_INVALID_PID				(NDS_USHORT)(0xFFFF)


#define CARNG_MAX_PID_NUM_PER_SESSION	(NDS_BYTE)(12)

/** @brief CARNG RETURN VALUES */
#define  CARNG_OK										(CARNG_STATUS)(0) /*!< @brief ok */
#define  CARNG_INVALID_ARGUMENT		(CARNG_STATUS)(1) /*!< @brief invalid argument */
#define  CARNG_ERROR								(CARNG_STATUS)(2) /*!< @brief error */

/** @brief SESSION ACTIVITY. */
#define  CARNG_ACTIVITY_RECORD			(NDS_ULONG)(1) /*!< @brief recording */
#define  CARNG_ACTIVITY_PLAYBACK		(NDS_ULONG)(2) /*!< @brief playback */

/** @brief STREAM ACTION */
#define  CARNG_STREAM_ADDED				(NDS_ULONG)(1) /*!< @brief new stream aded*/
#define  CARNG_STREAM_UPDATED			(NDS_ULONG)(2) /*!< @brief stream updated */
#define  CARNG_STREAM_REMOVED			(NDS_ULONG)(3) /*!< @brief stream removed */

/** @brief STREAM STATE */
#define  CARNG_STREAM_STATE_OK						(NDS_ULONG)(0) /*!< @brief stream operation succeded */
#define  CARNG_STREAM_STATE_UNDEFINED	(NDS_ULONG)(1) /*!< @brief stream operation undefined */
#define  CARNG_STREAM_STATE_FAILURE			(NDS_ULONG)(2) /*!< @brief stream operation failed */


CARNG_STATUS CARNG_SessionOpen	(MCM_MEDIACONN_HANDLE		mcm_handle,
								NDS_ULONG					activity,
								NDS_ULONG					*context_handle,
								CARNG_HANDLE				*session_handle);

CARNG_STATUS CARNG_SessionConfig(CARNG_HANDLE		session_handle,
								NDS_ULONG			x_connection,
								NDS_ULONG			config_id,
								NDS_BYTE			pid_info_array_size,
								CARNG_PID_INFO		*pid_info);


CARNG_STATUS CARNG_SessionConfigDone(
								CARNG_HANDLE		session_handle,
								NDS_ULONG			config_id,
								NDS_BYTE			pid_info_array_size,
								CARNG_PID_INFO		*pid_info);

/*
CARNG_STATUS CARNG_GetLinkedSessions(CARNG_HANDLE		session_handle,
									 NDS_BYTE			*num_linked_sessions,
									 CARNG_HANDLE		*linked_session_handle);
*/


CARNG_STATUS CARNG_SessionClose		(CARNG_HANDLE		session_handle);

CARNG_STATUS CARNG_SessionCloseDone	(CARNG_HANDLE		session_handle);

/* *** CARNG_Init is for CARANGE_stub only! ***
   replaces runLevelInit which was part of CARNG_RunLevelRequest mechanism */
uint32_t CARNG_Init(void);

#endif
