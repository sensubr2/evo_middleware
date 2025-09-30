#ifndef H_CA_PSC
#define H_CA_PSC

typedef struct
{
   NDS_USHORT year;     /* starts from zero */
   NDS_USHORT month;    /* from 0 to 11 */
   NDS_USHORT day;      /* from 0 to 30 */
   NDS_USHORT hours;    /* from 0 to 23 */
   NDS_USHORT minutes;  /* from 0 to 59 */
   NDS_USHORT seconds;  /* from 0 to 59 */
} CAPSC_DATE_TIME;

typedef struct
{
   NDS_USHORT ca_info_length;
   NDS_BYTE *ca_info;
} CAPSC_MONITOR;

/* IPPV_SLOT_DESCRIPTOR */
#ifdef CAPRJ_GET_EXTENDED_IPPV_SLOT_DATA
   #ifndef MAX_ENTITLEMENT_INFO_BYTES
      #define MAX_ENTITLEMENT_INFO_BYTES 4
   #endif
#endif
typedef struct {
   unsigned char   descriptor_tag;
   unsigned char   descriptor_length;
	unsigned char   ca_service_id[4];
   unsigned char   cost[4];
   unsigned char   entitlement_type;
   unsigned char   payment_method;
	unsigned char   account_slot_id[2];
   unsigned char   expiration_date[12]; /* see DATETIME Format */
   unsigned char   purchase_date[12];
   unsigned char   cancellation_date[12];
   unsigned char   viewed;
   unsigned char   cancelled;
	unsigned char   reported;
	unsigned char   analog_taping;
	unsigned char   digital_taping;
#ifdef CAPRJ_GET_EXTENDED_IPPV_SLOT_DATA
	unsigned char   maximum_extension_date[12];
    unsigned char   num_of_entitlement_info_bytes;
    unsigned char   additional_entitlement_info[MAX_ENTITLEMENT_INFO_BYTES];  /* padded with 0's */
   unsigned char   rent_duration[4];
#endif
} CAPSC_IPPV_SLOT_DESCRIPTOR;

/* CARD SLOT UPDATE DESCRIPTOR */
typedef struct {
	unsigned char    descriptor_tag;
	unsigned char    descriptor_length;
	unsigned char    slot_type;
	unsigned char    slot_number[2];
}CAPSC_CARD_SLOT_UPDATE_DESCRIPTOR;

/* IPPV RECORD HANDLE DESCRIPTOR */
typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    slot_number[2];
   unsigned char    ca_service_id[4];
} CAPSC_IPPV_RECORD_HANDLE_DESCRIPTOR;

typedef struct
{
   NDS_USHORT   info_length;
   NDS_BYTE     *info;
} CAPSC_PROGRAM_INFO;

enum
{
   CAPSC_PROGRAM_TYPE_DESC_TAG = 1,
   CAPSC_RECORD_STATUS_DESC_TAG = 2,
   CAPSC_PLAYBACK_STATUS_DESC_TAG = 3
};

enum
{
/* 0 = regular program, 1 = manual record program */
   CAPSC_REGULAR_PROGRAM,
   CAPSC_MANUAL_RECORD_PROGRAM
};

enum
{
    /* 1 = playback on master box, 2 = playback on remote box */
    CAPSC_PLAYBACK_LOCAL_EVENT =1,
    CAPSC_PLAYBACK_REMOTE_EVENT =2
};

typedef struct {
   unsigned char    descriptor_tag;
   unsigned char    descriptor_length;
   unsigned char    xconnection[4];
   unsigned char    type; /* 0 = regular program, 1 = manual record program */
} CAPSC_PROGRAM_TYPE_DESCRIPTOR;

/*verifier asks PSC what time is it*/
NDS_STATUS CA_PSC_GetSystemTime (CAPSC_DATE_TIME *system_time);
/*PSC sends in initilization real time to verifer*/
NDS_STATUS CA_PSC_InitSystemTime (CAPSC_DATE_TIME *system_time);
/*in play start (1) stop (0) call with info*/
NDS_STATUS CA_PSC_MonitorService (int start, CAPSC_MONITOR *serv_desc);
NDS_STATUS CA_PSC_MonitorServiceRequest (int start, CAPSC_MONITOR *serv_desc, CAPSC_PROGRAM_INFO *program_info);
/*to monitor if event period is over*/
NDS_STATUS CA_PSC_GetServiceStatus (CAPSC_MONITOR *serv_desc,
                                    int *service_data_length,
                                    char *service_data);

#endif
