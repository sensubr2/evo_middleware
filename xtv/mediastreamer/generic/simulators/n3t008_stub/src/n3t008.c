/*
 * Verifier Application Stubs
 */

#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h> /* exit() */
#include <sys/mman.h>
#include <sys/select.h> /* for FD_SET etc */
#include <stdint.h>
#include <assert.h>
#include <errno.h>
#include "ndstypes.h"
/* #include "ca_api.h" */
#include "cdlca.h"
#include "n3t008.h"
#include "n3t009.h"
/* #include "n3t002.h" */
/* for verifier IP definitions */
#include "ucos.h"
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "ofs.h"
#include "ip_util.h"


int mDebugEnabled = 1; /* 1 for debug, 0 for non-debug */

typedef struct
{
    NDS_USHORT year;     /* starts from zero */
    NDS_USHORT month;    /* from 0 to 11 */
    NDS_USHORT day;      /* from 0 to 30 */
    NDS_USHORT hours;    /* from 0 to 23 */
    NDS_USHORT minutes;  /* from 0 to 59 */
    NDS_USHORT seconds;  /* from 0 to 59 */
} CAPSC_DATE_TIME;

typedef struct {
NDS_BYTE authentication;
NDS_BYTE signature;
NDS_BYTE encryption;
} RPSECURITY;

typedef struct {
NDS_BYTE *phone_no;
void *login_script;
char *username;
char *password;
char *host_server;
char *targetapp;
}RPCONNECTPARAMS;



void print_buffer( const char *str, char *buffer, int len );

static char *gActivityName = "Activity";
static CDLCA_STATUS_UPDATE callback_func;

NDS_STATUS X_GetIrdIdentifier (X_RX_IDENTIFIER *ird_ident)
{
    ird_ident->receiver_type.manufacturer_id = 0xFF;
    ird_ident->receiver_type.model_type = 0xFF;
    ird_ident->receiver_type.hardware_type = 0xFF;
    ird_ident->auxilary_version = 0xFF;
    ird_ident->ird_core_version = 0xFF;
    return 0;
}

NDS_STATUS GetSmsCallbackData ( NDS_BYTE *data, int *data_length )
{
    return 0;
}


NDS_STATUS X_InstructSwDownload (X_SW_DOWNLOAD_EMM *start_download)
{
    return 0;
}

NDS_STATUS X_SwitchSwCode (X_SW_SWITCH_EMM *switch_param)
{
    return 0;
}

NDS_STATUS X_ProcessSoftwareDownloadAction (X_DOWNLOAD_ACTION *action)
{
    return 0;
}

NDS_STATUS IssueModemCommand(NDS_BYTE *command_string)
{
    return 0;
}

NDS_STATUS AccessModem(NDS_BYTE modem_access, NDS_USHORT timeout)
{
    return 0;
}

NDS_STATUS GetModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT timeout, NDS_USHORT *action_len)
{
    return 0;
}

NDS_STATUS PutModemString(NDS_BYTE *string, NDS_USHORT length, NDS_USHORT *actual_length)
{
    return 0;
}



NDS_STATUS X_GetIrdSerialNumber( NDS_ULONG *ird_serial_number )
{
    extern unsigned long TEST_CHAIN_IrdSerialNumber;
/*      RCA Clone */
/*     NDS_ULONG serial = 0x09237d29; */
/*      Random */
/*     NDS_ULONG serial = 0x531e2744; */
/*      Broadcom */
/*     \*ird_serial_number = 0x4670D894; */
/*     *ird_serial_number = 0xffffffff; */
/*      Brian's Tivo */
/*     NDS_ULONG serial = 0x532219E0; */

/*      According to n3t008 doc, this number should be used during debugging */
/*         *ird_serial_number = 0xf0f0f0f0; */
    

    *ird_serial_number = TEST_CHAIN_IrdSerialNumber;
    return NDS_OK;
}

int X_CompareServiceRef(X_SERVICE_REF *p_ref1, X_SERVICE_REF *p_ref2)
{
    return ((p_ref1->service_id == p_ref1->service_id) &&
	    (p_ref1->xponder_id == p_ref1->xponder_id) &&
	    (p_ref1->network_id == p_ref1->network_id));
}

NDS_STATUS X_GetHandleProperties( int request,
                                  NDS_ULONG data_handle,
                                  NDS_ULONG *flags )
{
    printf("N3T008_STUB: Called request %d, xconn %ld, flags %p\n", 
	    request, data_handle, flags );
	
    switch( request )
    {
	case CA_DATA_SOURCE:
	    printf("N3T008_STUB: CA_DATA_SOURCE unsupported\n");
	    break;
	case CA_DATA_DESTINATION:
	{
	    *flags = 0;
	    printf("N3T008_STUB: flags set to %d\n", (int)*flags);
	}
	break;
			
/* 	case CA_DATA_NODE_NAME: */
/* 	{ */
/* 	    strcpy( (char*)flags, "" ); */
/* 	} break; */
			
/* 	case CA_DATA_ACTIVITY: */
/* 	    strcpy( (char*)flags, gActivityName ); */
/* 	    break; */
		
	default:
	    printf("N3T008_STUB: WARNING: Unknown handle property %d\n", request );
	    assert(0);
    }
	
    return NDS_OK;
}

NDS_STATUS X_SetCwStatus(NDS_ULONG x_connection,
                         X_SERVICE_REF service,
                         NDS_ULONG stream_number,
                         NDS_ULONG stream_type,
                         STREAM_OPERATION operation,
                         NDS_BYTE cw_status )
{
    extern void CDLCA_CwStatusUpdated(uint32_t xcon,
				      int view_cw_valid, 
				      int rec_cw_valid);
    
    printf("N3T008_STUB: X_SetCwStatus called, xcon = %d, stream_number = %d,"
	   " stream_type = %d, operation = %d, cw_status %d\n",
	   x_connection, stream_number, stream_type, operation, cw_status);
	
/* 	MetaPlayer *mPlayer; */
/* 	mPlayer = MetaPlayer::getSingleton(); */
/* 	if(mPlayer != NULL) */
/* 		mPlayer->setCWStatusValid(cw_status & 0x01); */
/* 	else */
/* 		printf_WARN( "Failed to get player\n" ); */
    
    printf("N3T008_STUB: ********X_SetCwStatus Was Called***********************\n");
    CDLCA_CwStatusUpdated(x_connection,
			  ((cw_status & VALID_CW_MASK) != 0),
			  ((cw_status & VALID_RECORDING_CW_MASK) != 0));
    return NDS_OK;
}
#define MAX_NVRAM_AREAS 10
#define NVRAM_FILENAME "/NDS/bin/nvram.bin"

struct {
    char *base_addr;
    int size;
    int type;
} nvram_areas[ MAX_NVRAM_AREAS ];

NDS_USHORT nvram_next_area = 0;
char *gNvramBase = NULL;
unsigned int gNvramSectionOffset = 0;
int gNvramDev = -1;
int g_nvarm_fd = -1;
#define NVRAM_DEVICE_SIZE (32 * 1024)

void NvramInit( int nvram_dev )
{
    printf("N3T008_STUB: opening nvram device: %d\n", nvram_dev);

    gNvramDev = nvram_dev;

    if (gNvramDev < 0)
    {
	g_nvarm_fd = open(NVRAM_FILENAME, O_RDWR, O_TRUNC);
	if (errno == ENOENT)
	{
	    printf("N3T008_STUB: Creating a new nvram file %s\n", NVRAM_FILENAME);
	    g_nvarm_fd = open(NVRAM_FILENAME, O_RDWR | O_CREAT , S_IRUSR | S_IWUSR);
	}
	else if (g_nvarm_fd > 0)
	{
	    printf("N3T008_STUB: Using existing nvram file %s\n", NVRAM_FILENAME);
	}
	else
	{
	    printf("N3T008_STUB: error opening nvram file %s!\n", NVRAM_FILENAME);
	    exit(1);
	}
	if (lseek(g_nvarm_fd, NVRAM_DEVICE_SIZE, SEEK_SET) != NVRAM_DEVICE_SIZE)
	{
	    printf("N3T008_STUB: error when seeking in nvram file!\n");
	    exit(1);
	}
	if (write(g_nvarm_fd, "end", 4 ) != 4)
	{
	    printf("N3T008_STUB: error when writing in nvram file!\n");
	    exit(1);
	}
	    
	gNvramBase = (char*) mmap(0,
				  NVRAM_DEVICE_SIZE,
				  PROT_READ|PROT_WRITE, 
				  MAP_SHARED,
				  g_nvarm_fd, 
				  0);

	if ( gNvramBase == MAP_FAILED )
	{
	    printf("N3T008_STUB: mmap of nvram file failed\n");
	    exit(1);
	}
	    
	printf("N3T008_STUB: base addr %p\n", gNvramBase );
    }
    else
    {
	char	fname[32];

	sprintf(fname, "/dev/nds/nvram%d", gNvramDev);
		
	g_nvarm_fd = open(fname, O_RDWR);

	if (g_nvarm_fd < 0)
	{
	    printf("N3T008_STUB: can't open nvram device '%s'\n", fname);
	}

	gNvramBase = (char*)malloc(NVRAM_DEVICE_SIZE);
	if (gNvramBase == NULL)
	{
	    printf("N3T008_STUB: can't alloc mem for nvram device\n");
	}
	if (lseek(g_nvarm_fd, 0, SEEK_SET) != 0)
	{
	    printf("N3T008_STUB: error when seeking in nvram!\n");
	    exit(1);
	}

	if (read(g_nvarm_fd, gNvramBase, NVRAM_DEVICE_SIZE) < 0)
	{
	    printf("N3T008_STUB: Error when reading from nvram\n");
	}
    }
}

void NvramCleanup()
{
    int res;

    if (gNvramDev < 0)
    {
	if ((res = munmap(gNvramBase, NVRAM_DEVICE_SIZE)) != 0)
	{
	    printf("N3T008_STUB: Error when unmapping from memory the nvram file\n");
	}
    }
    else
    {
	if (lseek(g_nvarm_fd, 0, SEEK_SET) != 0)
	{
	    printf("N3T008_STUB: error when seeking in nvram!\n");
	    exit(1);
	}
	
	if (write(g_nvarm_fd, gNvramBase, NVRAM_DEVICE_SIZE) !=  NVRAM_DEVICE_SIZE)
	{
	    printf("N3T008_STUB: Error when writing to nvram\n");
	}

	free(gNvramBase);
    }
    close(g_nvarm_fd);
}

NDS_STATUS X_InitNvramArea(int nvram_area_size, 
			   NDS_USHORT nvram_area_type, 
			   NDS_USHORT *nvram_area_access_handle )
{
    printf("N3T008_STUB: handle %d size %d type %d\n", 
	    nvram_next_area + 1, nvram_area_size, nvram_area_type );
	
    if ( nvram_next_area > MAX_NVRAM_AREAS || 
	 gNvramSectionOffset + nvram_area_size > NVRAM_DEVICE_SIZE )
    {
	return INVALID_PARAMETER;
    }
	
    nvram_areas[ nvram_next_area ].base_addr = gNvramBase + gNvramSectionOffset;
    nvram_areas[ nvram_next_area ].size = nvram_area_size;
    nvram_areas[ nvram_next_area ].type = nvram_area_type;

    printf("N3T008_STUB: base addr %p\n", nvram_areas[ nvram_next_area ].base_addr );

    nvram_next_area++;
    gNvramSectionOffset += nvram_area_size;
		
    *nvram_area_access_handle = nvram_next_area;
	
    return NDS_OK;
}

NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle, 
			    int location, 
			    int length, 
			    NDS_BYTE *data )
{
    printf("N3T008_STUB: handle %d location %d len %d\n", 
	    nvram_area_access_handle, location, length );
	
    if ( nvram_area_access_handle > MAX_NVRAM_AREAS || nvram_area_access_handle == 0 )
    {
	printf("N3T008_STUB: Bad handle\n" );
	return INVALID_PARAMETER;
    }

    if ( location + length > nvram_areas[ nvram_area_access_handle - 1 ].size )
    {
	printf("N3T008_STUB: Out of bound write\n" );
	return INVALID_PARAMETER;
    }
	
    printf("N3T008_STUB: base addr %p\n", nvram_areas[ nvram_next_area ].base_addr );

    memcpy( nvram_areas[ nvram_area_access_handle - 1 ].base_addr + location, data, length );
	
    /* print for NDS debugging remove this eventually */
    if( nvram_areas[ nvram_area_access_handle - 1 ].type == 6 )
    {
	print_buffer( "NVRAMw", nvram_areas[ nvram_area_access_handle - 1 ].base_addr + location, length );
    }
    /* end NDS debugging support */

    printf("N3T008_STUB: copy complete\n");

    /* this file isn't closed so this makes sure data gets to disk. */
    if (msync(gNvramBase, NVRAM_DEVICE_SIZE, MS_ASYNC) != 0)
    {
	printf("N3T008_STUB: Error when synching the memory mapped file with the file\n");
    }

    return NDS_OK;
}

void DumpNvramByType(int type_to_dump)
{
    int i;
    for(i=0; i < MAX_NVRAM_AREAS; i++)
    {
	if( nvram_areas[ i ].type == type_to_dump )
	{
	    printf("N3T008_STUB: NVRAM area %d at base %p is type %d and length %d\n", 
		   i, nvram_areas[i].base_addr, nvram_areas[i].type, nvram_areas[i].size);
	    print_buffer("NVRAM", nvram_areas[i].base_addr, nvram_areas[i].size);
	}
    }
}

NDS_STATUS X_ReadNvramData( NDS_USHORT nvram_area_access_handle, int location, int length, NDS_BYTE *data )
{
    printf("N3T008_STUB: handle %d location %d len %d\n", nvram_area_access_handle, location, length );

    if ( nvram_area_access_handle > MAX_NVRAM_AREAS || nvram_area_access_handle == 0 )
    {
	printf("N3T008_STUB: Bad handle\n" );
	return INVALID_PARAMETER;
    }

    if ( location + length > nvram_areas[ nvram_area_access_handle - 1 ].size )
    {
	printf("N3T008_STUB: Out of bound write\n" );
	return INVALID_PARAMETER;
    }

    printf("N3T008_STUB: data %p location %p, length %d\n", 
	    data, nvram_areas[ nvram_area_access_handle - 1 ].base_addr + location, length );
	
    memcpy( data, nvram_areas[ nvram_area_access_handle - 1 ].base_addr + location, length );

    printf("N3T008_STUB: completed\n");

    return NDS_OK;
}

NDS_STATUS X_VerAllocateRam( int ram_size, NDS_BYTE **ram_adr )
{
    *ram_adr = (NDS_BYTE*)malloc( ram_size );
	
    return NDS_OK;
}

NDS_STATUS X_VerDeallocateRam( NDS_BYTE *ram_adr )
{
    free( ram_adr );
	
    return NDS_OK;
}

NDS_STATUS X_DataToIrd( int length, NDS_BYTE *data )
{
    return NDS_OK;
}

NDS_STATUS X_SetMaxNumComponents( int max_components )
{
    printf("N3T008_STUB: X_SetMaxNumComponents called, max = %d\n", max_components );
    return NDS_OK;
}

NDS_STATUS X_SetCasId( NDS_USHORT cas_id )
{
    printf("N3T008_STUB: X_SetCasId called, id = %d\n", cas_id);
    return NDS_OK;
}

NDS_STATUS X_CALoadFecm( NDS_ULONG x_connection, X_FECM_KEY fecm, API_PRIORITY api_apriority )
{
    return NDS_OK;
}

NDS_STATUS X_CAFreeFecm(NDS_ULONG x_connection, X_FECM_KEY fecm)
{
    return NDS_OK;
}

NDS_STATUS X_CAReadFecm(NDS_ULONG x_connection, X_FECM_KEY fecm,
                        NDS_ULONG stream_number, NDS_ULONG stream_type,
                        NDS_BYTE *fecm_buffer, NDS_USHORT *length)
{
    return NDS_OK;
}

NDS_STATUS X_GetCurrentGMTDateTime(X_DATETIME *dt )
{
    printf("N3T008_STUB: X_GetCurrentGMTDateTime: This funciton is commented out, because"
	   " gmtime_r() is not POSIX\n");
    
/*     struct tm gmt_time; */
/*     time_t t = time( NULL ); */
	
/*     gmtime_r( &t, &gmt_time ); */
	
/*     dt->year = gmt_time.tm_year; */
/*     dt->month = gmt_time.tm_mon; */
/*     dt->day = gmt_time.tm_mday; */
/*     dt->hours = gmt_time.tm_hour; */
/*     dt->minutes = gmt_time.tm_min; */
/*     dt->seconds = gmt_time.tm_sec; */
	
/*     printf("N3T008_STUB: X_GetCurrentGMTDateTime: time = %d:%d:%d, date = %d/%d/%d\n", */
/* 	   dt->hours, dt->minutes, dt->seconds, dt->day, dt->month, dt->year); */
    
    return NDS_OK;
}

NDS_STATUS X_SetClearModePermission(NDS_BYTE clear_mode_status)
{
    printf("N3T008_STUB: X_SetClearModePermission called, clear %s\n",
	   clear_mode_status==0?"not allowed":
	   clear_mode_status==1?"allowed":
	   "???");
    return NDS_OK;
}



void CaSetDebugEnable(int state)
{
    mDebugEnabled = state;
}

void CaDebugPrintLine(unsigned char *text)
{
#if 0
    int len = strlen( (char*)text );

/*      remove \r\n from end of lines if it's there.  */
    if ( text[ len - 1 ] == '\n' || text[ len - 1 ] == '\r' )
    {
	if ( text[ len - 2 ] == '\r' )
	    text[ len - 2 ] = 0;
	else
	    text[ len - 1 ] = 0;
    }
#endif
	
/*    if ( mDebugEnabled ) */
	printf("N3T008_STUB: VERIF DEBUG: %s\n", (char*)text );
}


void print_buffer( const char *str, char *buffer, int len )
{
	int i, buffer_i = 0;
	
	while ( len > 0 )
	{
		int cnt = len;
		printf("N3T008_STUB: %s: \n", str );
		
		if ( cnt > 8 )
			cnt = 8;
		
		for ( i = 0; i < cnt; i++ )
		{
		    printf("N3T008_STUB: 0x%02X \n", buffer[ buffer_i++ ] );
		}

		printf("N3T008_STUB: \n" );
		len -= cnt;
	}
}


/*
 * Verifier Application Event Handing
 */

/* #include <string.h> */
/* #include <time.h> */
/* #include <unistd.h> */

/* #include "logging.h" */
/* #include "verif_glue.h" */
/* #include "Purchaser.h" */

/* extern "C" { */
/* #include "n3t008.h" */
/* #include "n3t009.h" */
/* } */


void handle_ca_event_status_descriptor( uint32_t event_id, uint8_t *buf, int data_length )
{
	/*
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
   unsigned char   ca_condition_identifier[4];
   unsigned char   cw_status ;
   unsigned char   extra_authorizations;
   unsigned char   purchase_info_byte;
   unsigned char   ca_service_id[4];
} CA_EVENT_STATUS_DESCRIPTOR;
*/

	const int PURCHASE_BIT = 1;
	const int FUTURE_BIT = 2;
	
	CA_EVENT_STATUS_DESCRIPTOR *desc = (CA_EVENT_STATUS_DESCRIPTOR*)buf;
	
	if ( desc->cw_status & 1 )
		printf("N3T008_STUB: CW is valid" );
	else
		printf("N3T008_STUB: CW invalid" );
		
	if ( desc->purchase_info_byte & PURCHASE_BIT )
	{
/* 		gPurchaseable = true; */
		
		if ( desc->purchase_info_byte & FUTURE_BIT )
			printf("N3T008_STUB: Purchase of Future Event" );
		else
			printf("N3T008_STUB: Purchase of Current Event" );
	}
	else
	{
/* 		gPurchaseable = false; */
	}
}

void handle_exception_msg_descriptor( uint32_t event_id, uint8_t *buf, int data_length )
{
	static int current_osd = 0;
	
	switch ( buf[ 2 ] )
	{
		case CA_IDLE_EXCEPTION:
			if ( current_osd != 0 )
			{
				if ( current_osd == buf[ 3 ] || buf[ 3 ] == 0 )
				{
					printf("N3T008_STUB: \n\n\t\tClear Exception\n\n\n" );
					current_osd = 0;
				}
			}
			break;
			
		case CA_SHOW_GENERAL_OSD:
			if ( current_osd != 0 )
				printf("N3T008_STUB: Exception already shown" );
			
			current_osd = buf[ 3 ];
			printf("N3T008_STUB: \n\n\t\tShow Exception %d\n\n\n", buf[ 3 ] );
			break;
			
		case CA_SHOW_INFO_OSD:
			printf("N3T008_STUB: \n\n\t\tDisplay Exception %d\n\n\n", buf[ 3 ] );
			break;

		default:
			printf("N3T008_STUB: Unknown expection code" );			
	}
}

void handle_osd_msg_descriptor( uint32_t event_id, uint8_t *buf, int data_length )
{
	static char osd_text[ 128 ];
	
	OSD_MSG_DESCRIPTOR *desc = (OSD_MSG_DESCRIPTOR*)buf;
	   
	if ( desc->msg_number == DSS_CA_OSD_TEXT_PRESENT || desc->msg_number == CA_OSD_TEXT_PRESENT )
	{
		memcpy( osd_text, &desc->message_text, desc->msg_text_length );
		printf("N3T008_STUB: \n\n\t\tShow OSD %s\n\n\n", osd_text );
	}
	else if ( desc->msg_number == 0 )
		printf("N3T008_STUB: \n\n\t\tClear OSD\n\n\n" );
	else		
		printf("N3T008_STUB: \n\n\t\tShow OSD %d\n\n\n", desc->msg_number );
}

void handle_ca_event_status_event( uint32_t event_id, uint8_t *buf, int data_length )
{
	uint8_t *ptr = buf;
	
	while ( data_length > 0 )
	{
		uint8_t tag = ptr[ 0 ];
		uint8_t tag_length = ptr[ 1 ] + 2;
		
		if ( data_length < tag_length )
		{
			printf("N3T008_STUB: Bad tag length, longer than data left" );
			return;
		}
		
		switch( tag )
		{
			case EXCEPTION_DESCRIPTOR_TAG:
				handle_exception_msg_descriptor( event_id, ptr, tag_length );
				break;
			case OSD_MSG_DESCRIPTOR_TAG:
				handle_osd_msg_descriptor( event_id, ptr, tag_length );
				break;
			case CA_EVENT_STATUS_DESCRIPTOR_TAG:
				handle_ca_event_status_descriptor( event_id, ptr, tag_length );
				break;

			case SERVICE_IDENTIFIER_DESCRIPTOR_TAG:
			case STREAM_REFERENCE_DESCRIPTOR_TAG:
			case DATA_SOURCE_DESCRIPTOR_TAG:
				/* gPurchaser.handle_ca_status_descriptors( event_id, ptr, tag_length ); */
				break;
				
			default:
				printf("N3T008_STUB: Tag %x length %d", tag, tag_length );
				print_buffer( "VERIF_TAG", ptr + 2, tag_length - 2 );
				break;
		}		
		
		data_length -= tag_length;
		ptr += tag_length;
	}	
}

#define MAX_MSG_BUFFER_SIZE 255
#define DTV_APP_EVENT_BASE	0x8000

NDS_STATUS X_SendApplicationEvent(X_APP_ID application, NDS_ULONG event_id, NDS_BYTE payload_length, NDS_BYTE *payload)
{
	static uint8_t msg_buffer[ MAX_MSG_BUFFER_SIZE ];
	uint8_t *buf;
	int length = 0;
	int data_length = 0;
	NDS_STATUS res;

	if ( payload_length != 4 )
	{
		printf("N3T008_STUB: Badly formated event patload %d", payload_length );
		return NDS_OK;
	}
	
	printf("N3T008_STUB: event_id %lx, length %d", event_id, payload_length );
/* 	print_buffer( "EVENT", payload + 2, payload[ 1 ] ); */
	
	res = CaApi_GetCaEventPayloadLength( event_id, *((unsigned long*)payload), &length );

	if ( res != NDS_OK )
		printf("N3T008_STUB: Failed to get event length %d", res );
	
	if ( length > MAX_MSG_BUFFER_SIZE )
		buf = (uint8_t*)malloc( length );
	else
		buf = msg_buffer;
	
	/* Requests the CA Event Payload Data. */
	res = CaApi_GetCaEventPayload( event_id, *((unsigned long*)payload), length, &data_length, buf );

	if ( res != NDS_OK )
		printf("N3T008_STUB: Failed to get event data %d", res );
	
	switch ( event_id )
	{
		case DTV_APP_EVENT_BASE + CA_EV_CA_EVENT_STATUS:
			handle_ca_event_status_event( event_id, buf, data_length );
			break;
		
		case DTV_APP_EVENT_BASE + CA_EV_NUMBER_OF_PURCHASE_OPTIONS:
		case DTV_APP_EVENT_BASE + CA_EV_PURCHASE_OPTION_DATA:
		case DTV_APP_EVENT_BASE + CA_EV_PURCHASE_ACTION_FAILURE:
		case DTV_APP_EVENT_BASE + CA_EV_STORE_IPPV_RECORD:
			/* gPurchaser.handle_event( event_id, buf, data_length ); */
			break;
			
		default:
			print_buffer( "VERIF_EV", buf, data_length );
			break;
	}

	if ( buf != msg_buffer )
		free( buf );
	
	return NDS_OK;
}
/* static bool gPurchase = false; */

/* void GluePurchase() */
/* { */
/* 	printf("N3T008_STUB: Purchase program" ); */

/* 	gPurchaser.Purchase( 0 ); */
/* } */

/* void GlueGetPurchaseOptions() */
/* { */
/* 	printf("N3T008_STUB: Purchase options" ); */

/* 	gPurchaser.GetOptions(); */
/* } */

/* void GluePurchaseCancel() */
/* { */
/* 	printf("N3T008_STUB: Cancel purchase program" ); */

/* 	gPurchase = false; */
/* 	gPurchaser.Cancel(); */
/* } */


			    
/* Callback functions stubs */
NDS_STATUS ReturnPath_Connect (NDS_ULONG        *connection,
                               NDS_UBYTE        connect_type,
                               NDS_UBYTE        protocol_type,
                               RPCONNECTPARAMS  *params,
                               RPSECURITY       *security)
{
#ifdef WIN32
			   *connection = 0;
               connect_type = 0;
               protocol_type = 0;
               params->host_server = "";
               security->authentication = 0;
#endif

    return(0);
}

NDS_STATUS ReturnPath_Send (NDS_ULONG   connection,
                            NDS_BYTE    *send_data,
                            NDS_USHORT  *length)
{
#ifdef WIN32  
				connection = 0;
                *send_data = 0;
                *length = 0;
#endif

    return(0);
}

NDS_STATUS ReturnPath_Receive (NDS_ULONG    connection,
                               NDS_BYTE     *receive_data,
                               NDS_USHORT   *length,
                               NDS_USHORT timeout)
{
#ifdef WIN32 
			   connection = 0;
               *receive_data = 0;
               *length = 0;
               timeout = 0;
#endif

   return(0);
}

NDS_STATUS ReturnPath_Disconnect(NDS_ULONG connection)
{
#ifdef WIN32 
			   connection = 0;
#endif
    
    return(0);
}

static void Modem_Disconnect_CB(void *context)
{
/* 	TRACE_BEGIN( LOG_LVL_INFO ); */
	
/* 	if (context != modem) */
/* 	{ */
/* 		LOG("bad context"); */
/* 		return; */
/* 	} */
	
/* 	LOG("ReturnPath_Notify"); */
/* 	ReturnPath_Notify((NDS_ULONG)context, RP_EVENT_CONNECTION_LOST, 0); */
}


void InitN3t008(CDLCA_STATUS_UPDATE p_callback)
{    
#ifdef STBS  /* STBS nvram device works (opening a simulated nvram
		device does not) that why we pass 0 to the Init */
    NvramInit(0);
#else  /* on the BCM ref Box the nvram device is not implemented, so we
	  simulate it with a regular file, hence we pass -1 to the Init */
    NvramInit(-1);
#endif
}

/*verifier asks PSC what time is it*/
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time)
{    
    printf("N3T008_STUB: CA_PSC_GetSystemTime: This funciton is commented out, because"
	   " gmtime_r() is not POSIX\n");
    
/*     struct tm gmt_time; */
/*     time_t t = time( NULL ); */
	
/*     gmtime_r( &t, &gmt_time ); */
	
/*     system_time->year = gmt_time.tm_year; */
/*     system_time->month = gmt_time.tm_mon; */
/*     system_time->day = gmt_time.tm_mday; */
/*     system_time->hours = gmt_time.tm_hour; */
/*     system_time->minutes = gmt_time.tm_min; */
/*     system_time->seconds = gmt_time.tm_sec; */
	
    return NDS_OK;
}

enum
{
    CDI_EMM_REQUEST,
    CDI_ECM_REQUEST,
    CDI_TSCHANNEL_ID_REQUEST,
    CDI_DESC_REQUEST,
    CDI_SC_REQUEST
};
 
 
int CDI_TranslateXconnection(unsigned long x_connection, int request_type,
                             char *devfilename) {
    char *dev;
 
    switch (request_type)
    {
    case CDI_TSCHANNEL_ID_REQUEST:
        devfilename[0] = 0;
        return 0;
    case CDI_EMM_REQUEST:
#ifdef STBS
        dev = "/dev/nds/demux0/icam0/emmfilter";
#else
        dev = "/dev/nds/demux0/icam0/icamemmfilter";
#endif
        break;
    case CDI_ECM_REQUEST:
#ifdef STBS
        dev = "/dev/nds/demux0/icam0/ecmfilter";
#else
        dev = "/dev/nds/demux0/icam0/icamecmfilter";
#endif        
        break;
    case CDI_DESC_REQUEST:
        dev = "/dev/nds/demux0/icam0/descrambler";
        break;
    case CDI_SC_REQUEST:
#ifdef STBS
        dev = "/dev/nds/screader0";
#else
        dev = "/dev/nds/demux0/icam0/screader";
#endif
        break;
    default:
        return -1;
    }
 
    strcpy(devfilename, dev);
    return 0;
}


/* Yanor: implementing functions needed by verifier and that are supposed to be in casm
   (which is a glue between verfier and core) */
extern NDS_STATUS CancelFingerprint (void)
{
    return 0;
}

extern void GetFrameTime (NDS_BYTE *frame_time)
{
    return;
}


NDS_STATUS DisplayFingerprint (NDS_BYTE fingerprint_type, NDS_BYTE *fp_params)
{
    return 0;
}


void OfsApiActionSetRemoteLoginDetails(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

void OfsApiActionSetRemotePhoneNumber(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

int OFSConfigReturnPath(IP_NETWK_IFACE *if_config, OFSFNCLBK OFSSendClientEvent)
{
    return 1;
}

void OfsActionConfigReturnPath(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

void OfsApiActionConfigReturnPath(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

int OFSConfigServer(PROXY_SERVER *proxy_config, OFSFNCLBK client_id)
{
    return 1;
}

void OfsApiActionConfigProxyServer(MEMORY_TAG *proxy_tag)
{
    return;
}

int OFSConfigUserAgent(const NDS_UBYTE *user_agent, OFSFNCLBK client_id)
{
    return 1;
}

void OfsApiActionConfigUserAgent(MEMORY_TAG *user_agent_tag)
{
    return;
}

int OFSMakeConnection(OFSFNCLBK client_id)
{
    return 1;
}

int OFSSetSecurityMode(NDS_UBYTE *security_blob)
{
    return 1;
}

void OfsActionMakeConnection(OFSFNCLBK *client_id, OS_EVENT *mailbox,
    NDS_USHORT mailbox_count)
{
    return;
}

void OfsApiActionEstablishConnection(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

int OFSCloseConnection(OFSFNCLBK client_id)
{
    return 1;
}

void OfsActionCloseConnection(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

int OFSPost(const NDS_UBYTE *object_name, ULONG data_size, const NDS_UBYTE *p_data,
    OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv)
{
    return 1;
}

void OfsApiActionPostData(void *payload, OS_EVENT *mailbox, NDS_USHORT mailbox_count)
{
    return;
}

int OFSGetReturnPathStatus(OFSFNCLBK client_id, OPER_STATUS *ip_if_status)
{
    return 1;
}

STATUS OFSClose (OBJ_TAG object_tag)
{
    return 1;
}

/* Verifier Callback to indicate success or failure for MD reception */
USHORT NDS_MDStatus(ULONG x_connection, int status)
{
    printf("N3T008_STUB: NDS_MDStatus called, x_connection = %u, status = %d\n",
	   x_connection, status);
    return 1;
}



/******************************************************************************
 *  Function Name : fdSet
 *
 *  Description   : calls POSIX FD_SET macro which inserts an entry in fd list
 *
 *  Input Params  : socket  - socket to be inserted in fd list
 *                  fd      - list which contains entry to be inserted
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void fdSet(int socket, fd_set *fd)
{
  FD_SET(socket,fd);
}

/******************************************************************************
 *  Function Name : fdClr
 *
 *  Description   : calls POSIX FD_CLR macro which deletes entry from fd list
 *
 *  Input Params  : socket  - socket to be deleted from fd list
 *                  fd      - list which contains entry to be deleted
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void fdClr(int socket, fd_set *fd)
{
  FD_CLR(socket,fd);
}

/******************************************************************************
 *  Function Name : fdIsset
 *
 *  Description   : calls POSIX FD_ISSET macro to check if socket is in list
 *
 *  Input Params  : socket  - socket to search for
 *                  fd      - list which should be scanned
 *  Output Params : none
 *  Returns       : Nonzero if socket is in list, otherwise, returns 0.
 ******************************************************************************/
int fdIsset(int socket, fd_set *fd)
{
  return ((int) FD_ISSET(socket,fd));
}

/******************************************************************************
 *  Function Name : fdZero
 *
 *  Description   : calls POSIX FD_ZERO macro which clears all entries in list
 *
 *  Input Params  : fd - list which should be cleared 
 *  Output Params : none
 *  Returns       : none
 ******************************************************************************/
void fdZero(fd_set *fd)
{
  FD_ZERO(fd);
}

int GetSocketError(int socket)
{
    return ENXIO;
}

int ioctlsocket(int socket, long command, unsigned long *argp)
{
    return ioctl(socket, command, argp);
}


int closesocket(int socket)
{
    return close(socket);
}

