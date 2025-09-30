/* ---------------------------------------------------------------------------
             Copyright (c) 1998, OpenTV, Inc.
 -----------------------------------------------------------------------------
 *
 *			Palo Alto Campus (horn)	  Mar 16, 1998
 *
 *  30 June 1998 (evezzuto) added endianess macro to access certificate
 *               data.
 * ---------------------------------------------------------------------------

 FILENAME:      caglue.h REVISION:1.8
 LAST MODIFIED: 07/20/98 at 11:56:13

 ----------------------------------------------------------------------------*/


#include "n3t008.h"

#define MSG_TYPE_COPYPROTECT	32
#define MAX_CPPROT_DATA_LENGTH	21

#define CLEAR_AND_RUNNING 0
#define SCRAMBLED_AND_RUNNING 1
#define CLEAR_AND_NOT_RUNNING 2
#define SCRAMBLED_AND_NOT_RUNNING 3

#define C_C_STREAM_RUNNING 40
#define C_S_STREAM_RUNNING 41
#define C_C_STREAM_WAITING 42
#define C_S_STREAM_WAITING 43

/* GLOBALS */
extern int Cpprot_flag;
extern NDS_BYTE Mac_Buffer[MAX_CPPROT_DATA_LENGTH];
extern NDS_BYTE Mac_Buffer_length;
extern semaphore_id_t Macrovision_semaphore;

extern void CAglue_init( void );

extern void ca_modem_glue_init(void);

extern int nvram_private_get_size(void);
extern int nvram_private_write(unsigned short offset, unsigned short size, const unsigned char *data);
extern int nvram_private_read(unsigned short offset, unsigned short size, unsigned char *data);

extern int o_sky_check_stream_status(unsigned char *svc, NDS_BYTE type, NDS_BYTE track);

extern bool SU_running(void);
extern bool any_app_running(void);
extern bool EH_hook( optv_message *u_msg, optv_message *q_msg );
extern bool GetCpprotData(NDS_BYTE *length, NDS_BYTE *data);

extern int GetMaxNumOfActiveApps( int *max_app_num);
extern void EPG_SetStandbyMode( int mode);

extern int32 AddBlacklistItem(	u_int32 app_id,
								u_int32 app_mask,
								u_int32	prod_id,
								u_int32	prod_mask);

extern int32 RemoveBlacklistItem(u_int32 app_id,
								u_int32 app_mask,
								u_int32	prod_id,
								u_int32	prod_mask);

extern int32  SetApplicationPrivilegeMask(u_int32 app_id, u_int32 prod_id,
	u_int32 privilege_mask);
extern int32  GetApplicationPrivilege(u_int32 app_id, u_int32 prod_id,
	u_int32 *privilege);
extern int32  SetGlobalPrivilegeMask(u_int32 privilege_mask);
extern int32  GetGlobalPrivilegeMask(u_int32 *privilege_mask);

/* these functions allows knowledge of whether the request to kill running app is
   from CA. Need for CR111. 2/17/99 */
bool CA_requested_kill( void );
void reset_CA_requested_kill( void );
								
/***
 ***  macros from endian.h to allow endiannes resolution in data access
 ***/

#define peek_u_char(p,offset)    (*((u_int8 *)(p)+(offset)))

#if defined(__BYTE_ALIGN__) && defined(__BIG_ENDIAN__)

#define bigendian_upeek4(p)		( *( (u_int32 *)(p) ) )
#define bigendian_upeek2(p)		( *( (u_int16 *)(p) ) )

#else	/* ! __BYTE_ALIGN__ or ! __BIG_ENDIAN__ */


#define bigendian_upeek4(p)	( ((u_int32)peek_u_char(p,0) << 24) \
				  			| ((u_int32)peek_u_char(p,1) << 16) \
				  			| ((u_int32)peek_u_char(p,2) <<  8) \
				  			| peek_u_char(p,3))

#define bigendian_upeek2(p)	( (peek_u_char(p,0) << 8) \
				    		| peek_u_char(p,1))

#endif /* __BYTE_ALIGN__ __BIG_ENDIAN__ */

/******************************** end of file *******************************/

