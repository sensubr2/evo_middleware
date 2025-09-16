#include <stdint.h>  /* for uint8_t */


#define MIN_SECTION_SIZE	(3)

extern void parsePAT(uint8_t *p_section_mem, unsigned int section_length);
extern void parseTDTTOT(uint8_t *p_section_mem, unsigned int section_length);
extern void parseNIT(uint8_t *p_section_mem, unsigned int section_length);
extern void parseSDT(uint8_t *p_section_mem, unsigned int section_length);
extern void parsePMT(uint8_t *p_section_mem, unsigned int section_length);

extern uint32_t getTimeFromStream(void);

extern int DVB_initialise(int demux_id, int tschannel_id, int tpidfilter_id);
extern int DVB_newTransportStream(void);
extern int DVB_getNumServices(void);
extern int DVB_getServicePIDs(int service_idx, unsigned int *video_pid, unsigned int * video_type, unsigned int *audio_pid, unsigned int * audio_type, unsigned int *pcr_pid);
extern char *DVB_getServiceName(int service_idx);
