/* Database configuration_release index = 3 */
#define GSKDATA_RSA_SIGNATURE_SIZE   256
#define GSKDATA_CMDS_MAX             256

#define GSKDATA_BYTES_PER_PAGE       128
#define GSKDATA_CONF_GEN_PURP_BYTES  112
#define GSKDATA_TOTAL_RESIDENT_PAGES 6
#define GSKDATA_TOTAL_OVERLAY_PAGES  41   /* Total of all overlays */
#define GSKDATA_NUM_SIGNATURES       1
#define GSKDATA_NUM_OVERLAYS         1

#define GSKDATA_TOTAL_RESIDENT_SIZE  (GSKDATA_TOTAL_RESIDENT_PAGES * GSKDATA_BYTES_PER_PAGE)
#define GSKDATA_TOTAL_OVERLAY_SIZE   (GSKDATA_TOTAL_OVERLAY_PAGES * GSKDATA_BYTES_PER_PAGE)

#define GSKDATA_NUM_PUB_OTP_SETS  1

struct GSKDATA_AuthParams   /* Parameters for authentication, whether for configuration, resident, or overlays */
{
	unsigned long askm_ctrl;
	unsigned long auth_ctrl;
	unsigned int sig_index;
};

struct GSKDATA_Ovl_Params
{
	struct GSKDATA_AuthParams ovl_auth;
	unsigned int ovl_offset;   /* In Overlay, in units of pages */
	unsigned int ovl_len;      /* In units of pages */
};

struct GSKDATA_Pub_Otp_Set
{
	unsigned char MinConfVer;
	unsigned char RsaIndex;
	unsigned char BID;
	unsigned short VID;
	unsigned short OID;
};

extern  struct GSKDATA_Pub_Otp_Set GSKDATA_otp_tb[GSKDATA_NUM_PUB_OTP_SETS];
extern unsigned short  GSKDATA_Otp_PubVID;
extern unsigned char   GSKDATA_Otp_PubRsaIndex;
extern unsigned char   GSKDATA_OverrideOID;
extern unsigned long   GSKDATA_VenVersion;
extern unsigned short  GSKDATA_PackVersion;
extern unsigned char   GSKDATA_VenMemorySize;

extern unsigned char  GSKDATA_RSA_signatures[GSKDATA_NUM_SIGNATURES][GSKDATA_RSA_SIGNATURE_SIZE];
extern unsigned long  GSKDATA_conf_except_mask;
extern unsigned long  GSKDATA_conf_bound;
extern unsigned long  GSKDATA_conf_param1;
extern unsigned long  GSKDATA_conf_param2;
extern unsigned char  GSKDATA_conf_gen_purp[GSKDATA_CONF_GEN_PURP_BYTES];

extern  struct GSKDATA_AuthParams GSKDATA_conf_auth;
extern unsigned char  GSKDATA_resident[GSKDATA_TOTAL_RESIDENT_SIZE];
extern  struct GSKDATA_AuthParams GSKDATA_res_auth;
extern unsigned char  GSKDATA_overlay[GSKDATA_TOTAL_OVERLAY_SIZE];
extern  struct GSKDATA_Ovl_Params GSKDATA_ovl_tbl[GSKDATA_NUM_OVERLAYS];

extern int  GSKDATA_cmds[GSKDATA_CMDS_MAX];

extern int  GSKDATA_default_overlay;
