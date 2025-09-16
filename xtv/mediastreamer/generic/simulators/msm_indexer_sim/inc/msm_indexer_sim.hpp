#ifndef __MSM_INDEXER_SIM_HPP__
#define __MSM_INDEXER_SIM_HPP__
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */
    
#define  MSM_INDEXER_SIM_SUBLICENSE_MAX_LENGTH  64

    typedef struct __attribute__ ((__packed__)) MSM_INDEXER_SIM_SERVER_INDEXER_ENTRY_TAG {
	uint64_t packet;
	uint64_t time;        
	uint8_t  sublicense[MSM_INDEXER_SIM_SUBLICENSE_MAX_LENGTH]; 	
	uint16_t sublicense_length; 
	uint8_t  __padding[6]; /* Padding for 64 bit machines */
    } INDEXER_ENTRY;

    typedef void *MSM_INDEXER_SIM_HANDLE;
    typedef void (*MSM_INDEXER_SIM_LISTENER) (MSM_INDEXER_SIM_HANDLE handle,
					      INDEXER_ENTRY assignment,
					      void *user_data_cookie);


    bool MSM_INDEXER_SIM_OpenLicense(
	void **p_handle,
	char *license_identifier, 
	uint16_t license_identifier_length);

    bool MSM_INDEXER_SIM_CloseLicense(void *handle);
    
    bool MSM_INDEXER_SIM_SetSublicense(
	void *handle,
	uint64_t packet, 
	uint8_t *sublicense,
	uint16_t sublicense_length);
    
    
    bool MSM_INDEXER_SIM_GetFirstAssignment(
	void *handle,
	INDEXER_ENTRY *p_sublicense);
    
    bool MSM_INDEXER_SIM_GetNextSublicensesFromPacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool MSM_INDEXER_SIM_GetNextSublicensesAfterPacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool MSM_INDEXER_SIM_GetPreviousSublicensesBeforePacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool MSM_INDEXER_SIM_GetPreviousSublicensesFromPacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool MSM_INDEXER_SIM_SetListener(
	void *handle,
	void *user_data,
	MSM_INDEXER_SIM_LISTENER listener);

    bool MSM_INDEXER_SIM_RemoveListener(
	void *handle);


#ifdef __cplusplus
}
#endif /* __cplusplus */


#ifdef __cplusplus
#include <stdio.h>
#include <pthread.h>

class MSM_INDEXER_SIM_SERVER
{

public:

    void Sync();
    void UnSync();
    
protected:
/* Methods*/
    MSM_INDEXER_SIM_SERVER();
    ~MSM_INDEXER_SIM_SERVER();

    bool IsHandleValid(void *handle);
    void *FindEmptyHandle(); 

    bool OpenLicenseSync(
	void **p_handle,
	char *license_identifier, 
	uint16_t license_identifier_length);

    bool CloseLicenseSync(void *handle);
    
    bool SetSublicenseSync(
	void *handle,
	uint64_t packet, 
	uint8_t *sublicense,
	uint16_t sublicense_length);
    
    
    bool GetFirstAssignmentSync(
	void *handle,
	INDEXER_ENTRY *p_sublicense);
    
    bool GetNextSublicensesFromPacketSync(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool GetNextSublicensesAfterPacketSync(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool GetPreviousSublicensesBeforePacketSync(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool GetPreviousSublicensesFromPacketSync(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    bool SetListenerSync(
	void *handle,
	void *user_data,
	MSM_INDEXER_SIM_LISTENER listener);

    bool RemoveListenerSync(
	void *handle);

protected:
    
    class MSM_INDEXER_SIM_LICENSE
    {
    public:
	MSM_INDEXER_SIM_LICENSE();
	~MSM_INDEXER_SIM_LICENSE();	
	bool IsValid();
	bool OpenLicense(char *license_identifier, uint16_t license_identifier_length);
	bool CloseLicense();

	bool SetSublicense(
	    uint64_t packet, 
	    uint8_t *sublicense,
	    uint16_t sublicense_length);


	bool GetFirstAssignment(INDEXER_ENTRY *p_sublicense);
	
	bool GetNextSublicensesFromPacket(
	    uint64_t from_packet, 
	    uint16_t sublicenses_array_length,
	    INDEXER_ENTRY *sublicenses_array, 
	    uint16_t *returned_sublicenses_array_length);

	bool GetNextSublicensesAfterPacket(
	    uint64_t from_packet, 
	    uint16_t sublicenses_array_length,
	    INDEXER_ENTRY *sublicenses_array, 
	    uint16_t *returned_sublicenses_array_length);

	bool GetPreviousSublicensesBeforePacket(
	    uint64_t from_packet, 
	    uint16_t sublicenses_array_length,
	    INDEXER_ENTRY *sublicenses_array, 
	    uint16_t *returned_sublicenses_array_length);

	bool GetPreviousSublicensesFromPacket(
	    uint64_t from_packet, 
	    uint16_t sublicenses_array_length,
	    INDEXER_ENTRY *sublicenses_array, 
	    uint16_t *returned_sublicenses_array_length);

	bool SetListener(
	    void *user_data,
	    MSM_INDEXER_SIM_LISTENER listener);

	bool RemoveListener();
	
	bool IsSameLicense(
	    char *license_identifier, 
	    uint16_t license_identifier_length);

	bool IsSameLicense(
	    MSM_INDEXER_SIM_LICENSE *l);


    private:
	FILE                     *m_fd;
	void                     *m_user_data_cookie;
	MSM_INDEXER_SIM_LISTENER m_listener;
	bool                     m_is_valid;
	uint8_t                  *m_license_identifier;
	uint16_t                 m_license_identifier_length;
	int                      m_ref_count; /* ref_count must be in <0, 1, 2> */

	bool PositionFileFromPacket(uint64_t from_packet);

    };


    /* Definitions: */
    static const int MAX_LICENSES = 8; 

    /* Members: */
    MSM_INDEXER_SIM_LICENSE m_opened_licenses[MAX_LICENSES];
    pthread_mutex_t m_mutex;
    static MSM_INDEXER_SIM_SERVER m_server_instance;


public:
    static bool OpenLicense(
        void **p_handle,
        char *license_identifier,
        uint16_t license_identifier_length);

    static bool CloseLicense(void *handle);
    
    static bool SetSublicense(
	void *handle,
	uint64_t packet, 
	uint8_t *sublicense,
	uint16_t sublicense_length);
    
    
    static bool GetFirstAssignment(
	void *handle,
	INDEXER_ENTRY *p_sublicense);
    
    static bool GetNextSublicensesFromPacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    static bool GetNextSublicensesAfterPacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    static bool GetPreviousSublicensesBeforePacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    static bool GetPreviousSublicensesFromPacket(
	void *handle,
	uint64_t from_packet, 
	uint16_t sublicenses_array_length,
	INDEXER_ENTRY *sublicenses_array, 
	uint16_t *returned_sublicenses_array_length);
    
    static bool SetListener(
	void *handle,
	void *user_data,
	MSM_INDEXER_SIM_LISTENER listener);

    static bool RemoveListener(
	void *handle);

};
#endif /* __cplusplus */
#endif /* __MSM_INDEXER_SIM_HPP__ */
