#ifndef CDI_PORTING_H
#define CDI_PORTING_H

enum{
	CDI_EMM_REQUEST,
	CDI_ECM_REQUEST,
	CDI_TSCHANNEL_ID_REQUEST,
	CDI_DESC_REQUEST,
	CDI_SC_REQUEST,
	CDI_ECM_CORRUPTOR_REQUEST,
	CDI_REMUX_REQUEST,
    CDI_SECONDARY_SCRAMBLING_CONTROL_REQUEST,
    CDI_SECONDARY_SCRAMBLING_CHANNEL_REQUEST,           
    CDI_SECONDARY_SCRAMBLING_ATTACH_REQUEST,          
	CDI_ICAM_CONTROL_REQUEST,
	CDI_CONTROL_REQUEST,
	CDI_TPID_ID_REQUEST,
	CDI_TPID_TRANSLATE_CMD,
	CDI_EMM_SECTION_TRANSLATE_CMD,
	CDI_TPID_ID_RELEASE,
	CDI_NVRAM_REQUEST
};

typedef struct  
{
	unsigned char	flags;
	unsigned char	num_ts_channels;
	unsigned char	*ts_channels;
}CDI_ICAM_INFO;

typedef struct  
{
   unsigned char tpid_id;
   unsigned char *tpid_device_name;
}CDI_TPID_DEVICE_INFO;

#define CDI_ICAM_SC_PRESENT_FLAG			0x01
#define CDI_ICAM_EMM_FILTERS_PRESENT_FLAG   0x02
#define CDI_ICAM_ECM_FILTERS_PRESENT_FLAG   0x04
#define CDI_ICAM_DESCRAMBLERS_PRESENT_FLAG  0x08

extern void CDI_Init(void);
extern int CDI_TranslateXconnection(unsigned long x_connection, int request_type, char *buffer);
extern int CDI_GetIcamInfo(unsigned long x_connection, CDI_ICAM_INFO *info);


#endif /*CDI_PORTING_H */

