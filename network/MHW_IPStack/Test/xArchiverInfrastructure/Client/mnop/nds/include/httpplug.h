#ifndef H_HTTP_PLUGIN
#define H_HTTP_PLUGIN

http_data_plugin *bib_plugin_init();

int plugin_process_flags( void *session_data, http_hdr_t *hdr, int flags, int state, void **cookie );
int plugin_modify_outgoing( void **cookie, http_hdr_t *hdr, char *data, int *len);
int plugin_modify_incoming_hdr( void **cookie, http_hdr_t *hdr );
int plugin_modify_incoming_data( void **cookie, char *data, int *len);
void plugin_free_txn( void **cookie );

#define HTTP_STATE_BIAUTH_COMPLETE 0x1

/*
 * An instance of the following structure is created
 * in the process_flags() function. for every transaction 
 * that needs modification. A pointer to the same is stored 
 * in the cookie. It is destroyed in free_txn() function
 */

typedef struct {
	CAHANDLE	session;	/* Data relating to this session */
	int	state;			/* session state, identifying whether bilateral authentication was completed or not */
	int	req_flags;		/* Type of compression on outgoing data */
	int	resp_flags;		/* Type of compresssion on incoming data */
	char  cahdr[MAX_CA_FIELD_LEN]; /* http header buffer for the next step */
} data_mod_tag;


#endif /* _HTTP_DUMMY_PLUGIN_H_ */

