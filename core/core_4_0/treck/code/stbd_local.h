/**	GROUPS PART	**/

struct diag_group
	{
	long diag_stbmodelnumber;
	u_long diag_stbserialnumber;
	long diag_smartcardid;
	char diag_softwareversion[MAX_STRING_LEN];
	long diag_hardwareversion;
	int diag_downloadstatus;
	long diag_bouquetid;
	char diag_docsismac[MAX_STRING_LEN];
	char diag_motherboardmac[MAX_STRING_LEN];
	char diag_usbexternalmac[MAX_STRING_LEN];
	int diag_vodnodegroupid;
	char diag_currentdateandtime[MAX_STRING_LEN];
	int diag_tunestatus;
	};

/***	Functions Prototypes	***/



extern long *tfdiag_group_info_get(u_char , int * );


