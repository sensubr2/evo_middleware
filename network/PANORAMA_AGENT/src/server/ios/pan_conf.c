
typedef struct ConfFile_t {
	char *file_name;
	char *content;
} ConfFile_t;

PANMW_ATTRIB_T g_attr[] = {
		{PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR, {.dt = PAN_DATATYPE_string, {.string = NULL}}},
		{PANMW_ATTR_CODE_S_CFG_FILE, {.dt = PAN_DATATYPE_string, {.string = "pan.cfg"}}},
		{PANMW_ATTR_CODE_S_GENERIC__CPE_PROFILE,{.dt = PAN_DATATYPE_string, {.string = "GW"}}},
		{PANMW_ATTR_CODE_S_GENERIC__CPE_DESCRIPTION, {.dt = PAN_DATATYPE_string, {.string = "cox iApp"}}},
		{PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY, {.dt = PAN_DATATYPE_uint32, {.uint32 = 5}}},
		{PANMW_ATTR_CODE_U_MAIN_THREAD__STACKSIZE, {.dt = PAN_DATATYPE_uint32, {.uint32 = 32768}}},
		{PANMW_ATTR_CODE_U_SAMPLER__INTERVAL, {.dt = PAN_DATATYPE_uint32, {.uint32 = 60}}},
		{PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, {.dt = PAN_DATATYPE_string, {.string = "http://10.63.3.64:4444/acs"}}},
		{PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME, {.dt = PAN_DATATYPE_string, {.string = "eric"}}},
		{PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD, {.dt = PAN_DATATYPE_string, {.string = "eric"}}},
		{PANMW_ATTR_CODE_S_CWMP_ACS__CA_CERT_FILE, {.dt = PAN_DATATYPE_string, {.string = "/NDS/config/cert.pem"}}},
		{PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_RETRIES, {.dt = PAN_DATATYPE_uint32, {.uint32 = 5}}},
		{PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_INTERVAL,{.dt = PAN_DATATYPE_uint32, {.uint32 = 60}}},
	};

unsigned int g_attr_size = sizeof(g_attr) / sizeof(PANMW_ATTRIB_T);

ConfFile_t theConf[] = {
	{
		.file_name = "pan.cfg",
		.content =
		"		[files]\n"
		"		sampler_db_file_partition=\"FLASH\"\n"
		"		persistent_configuration_file_relative_path=\"/\"\n"
		"		default_storage_dir=\"/NDS/config\"\n"
		"		sampler_db_file_relative_path=\"/\"\n"
		"		persistent_configuration_file_partition=\"FLASH\"\n"
		"		[SYSTEMUTIL_THREAD]\n"
		"		PANORAMA_MWF_SYSINIT_THREAD_PRIO=5\n"
		"		PAN_CLIENT_PRIO=5\n"
		"		PANORAMA_MWF_SYSINIT_THREAD_STACKSIZE=8192\n"
		"		PAN_CLIENT_STACKSIZE=8192\n"
		"		[main_thread]\n"
		"		priority=5\n"
		"		stacksize=32768\n"
		"		[mem_pool]\n"
		"		chunk_size=65536\n"
		"		flags=0\n"
		"		name=\"PAN_MAIN_MEMORY_POOL\"\n"
		"		size=466944\n"
		"		[PANORAMA_MWF_MEMMAN_CONFIGURATION]\n"
		"		PANORAMA_MWF_POOL_FLAG=0\n"
		"		PANORAMA_MWF_POOL_NAME=\"PANORAMA_MWF_POOL\"\n"
		"		PANORAMA_MWF_POOL_SIZE=460\n"
		"		[client_mem_pool]\n"
		"		size=18432\n"
		"		[cwmp_acs]\n"
		"		username=\"eric\"\n"
		"		discovery_interval=600\n"
		"		password=\"eric\"\n"
		"		discovery_retries=3\n"
		"		default_url=\"http://10.63.3.64:39035\"\n"
		"		[generic]\n"
		"		cpe_profile=\"GW\"\n"
		"		cpe_description=\"Horizon Gateway CPE\"\n"
		"		pan_cfg_ver=1\n"
		"		[cwmp_periodic_inform]\n"
		"		interval=60\n"
		"		enabled=0\n"
		"		[cwmp_conn_req]\n"
		"		username=\"alice\"\n"
		"		password=\"andorra\"\n"
		"		realm=\"Panorama\"\n"
		"		port=48164\n"
		"		[sampler]\n"
		"		interval=60\n"
		"		capacity=256"
	},
	{
		.file_name = NULL,
		.content = NULL
	}
};

