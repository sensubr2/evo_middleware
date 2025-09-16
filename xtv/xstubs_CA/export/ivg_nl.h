#ifndef H_IVG_NL
#define H_IVG_NL

#define BROADCAST_NOTIFICATION_ARRIVED			0
#define BROADCAST_NOTIFICATION_UPDATE           1
#define BROADCAST_NOTIFICATION_DELETED          2

int NL_GetBroadcastNotificationPayloadLength ( unsigned long handle, int *payload_length );

int NL_GetBroadcastNotificationPayload ( unsigned long handle, int buf_size,
											int *data_length, char *data_buffer );

int NL_GetNumBroadcastNotifications ( int *num_notifications );

int NL_GetBroadcastNotificationHandles ( int *num_items, unsigned long *handles );

int NL_MarkBroadcastNotification ( unsigned long handle, int mark_type, unsigned long mark_value );

int NL_SetConfigurationParameter ( char *config_desc );

/* Return code values */
#define NL_OK							0
#define NL_INVALID_HANDLE				1
#define NL_BUFFER_TOO_SMALL				2
#define NL_INVALID_MARK_TYPE			3
#define NL_UNKNOWN_MARK_VALUE			4
#define NL_UNKNOWN_DESCRIPTOR			5
#define NL_UNKNOWN_CLIENT				6
#define NL_LIBRARY_DISABLED				32
#define NL_ACCESS_DECLINED				(-1)

/* Function called by the NL */
int NL_SendApplicationNotification( unsigned long event, unsigned long handle );

/* Mark type definition */
#define SYSTEM_MARK		0
#define CUSTOM_MARK		1

/* System mark bit flags */
#define NL_SYSMARK_NEW_NOTIFICATION				0x00000002
#define NL_SYSMARK_UPDATED_NOTIFICATION			0x00000004
#define NL_SYSMARK_DELETED_NOTIFICATION			0x00000008
#define NL_SYSMARK_UNDER_IPA_NOTIFICATION		0x00000010
#define NL_SYSMARK_SHOWN_TO_USER_NOTIFICATION	0x00000020

/* Notification mark actions */
#define NOTIFICATION_PROCESSED		0
#define DELETE_NOTIFICATION			1
#define REMOVE_NOTIFICATION			2
#define UNDER_IPA_CONTROL			3
#define SHOWN_TO_SUBSCRIBER			4

/* Configuration Descriptor tags */
#define NL_LED_CONFIG_DESCRIPTOR			0x20
#define NL_LIBRARY_CONTROL_DESCRIPTOR		0x21

/* Event Payload Descriptor tags */
#define NL_CONTENT_PROVIDER_DESCRIPTOR		0x10
#define NL_USER_NAME_DESCRIPTOR				0x11
#define NL_USER_DATA_DESCRIPTOR				0x12
#define NL_MARK_DESCRIPTOR					0x13
#define NL_TIME_STAMP_DESCRIPTOR			0x14
/* Informational section: Event Payload descriptors */
/*
Content Provider Descriptor:
Field		Length	Descriptor
-------------------------------
Tag			1 byte	NL_CONTENT_PROVIDER_DESCRIPTOR
Length		1 byte	Will indicate 6 bytes for this version of the descriptor
CP ID		4 bytes	Unsigned long value transferred as MSB first.
NOTE_ID		2 bytes	Unsigned short value transferred as MSB first.

User Name Descriptor:
Field		Length	Descriptor
-------------------------------
Tag			1 byte	NL_USER_NAME_DESCRIPTOR
Length		1 byte	Will indicate 2 + actual name length for this version of the descriptor
Name type	1 byte	Must be 0. If other value specified the application must ignore the name
					unless this value is known to the application.
Name length	1 byte	Length of the following name filed.
Name		var		Name encoded in accordance to the type filed above.
					For type 0 the name is regular ASCII string without NULL terminator.

User Data descriptor:
Field		Length	Descriptor
-------------------------------
Tag			1 byte	NL_USER_DATA_DESCRIPTOR
Length		1 byte	Will indicate the amount of user data bytes
data		var		GIGO for the NL

NL Mark Descriptor:
Field		Length	Descriptor
-------------------------------
Tag			1 byte	NL_MARK_DESCRIPTOR
Length		1 byte	Will indicate 8 bytes for this version of the descriptor
System mark	4 bytes	Unsigned long value transferred as MSB first. Described above.
Custom Mark	4 bytes	Unsigned long value transferred as MSB first. Described above.

*/

/* Definitions for Native Client access */
#define NL_FIRST_NATIVE_CLIENT_CP_ID		4090  /* 5 native clients are reserved */

typedef void NL_NOTIFY_NATIVE_CLIENT ( int client_id, unsigned long event, unsigned long handle );

int NL_RegisterNativeClient ( int client_id, NL_NOTIFY_NATIVE_CLIENT *func, unsigned long cp_id );

int NL_UnregisterNativeClient ( int client_id ); 


#endif
