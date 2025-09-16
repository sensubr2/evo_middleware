#ifndef  _DRM_SERVER_HPP_
#define  _DRM_SERVER_HPP_

#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS
#include <pthread.h>
#include <semaphore.h>
#endif

#include <cstdlib>
#include <cstdio>

#include "drm_sim_client.hpp"

#ifdef __cplusplus
extern "C"
{
#endif

#include "ms_vgc_drm_content.h"
#include "ms_vgc_drm.h"

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class DRM_SERVER
{
public:
    void SetUserData(VGC_DRM_HANDLE handle, uint32_t user_data);
    void GetUserData(VGC_DRM_HANDLE handle, uint32_t *user_data);

    void Operate(
	VGC_DRM_HANDLE obj_handle, 
	const uint8_t* src, 
	uint8_t* inter, 
	uint8_t* dest, 
	uint32_t length, 
	uint32_t cookie);

    bool SetNotifyCallback(VGC_DRM_HANDLE handle, VGC_DRM_ClientNotify *cb);
    bool SetOperationCallbcack(VGC_DRM_HANDLE handle, VGC_DRM_CONTENT_OperationNotify *cb);
      
    bool CreateObject(VGC_DRM_HANDLE *p_handle);
    bool DestroyObject(VGC_DRM_HANDLE handle);


    bool GetCryptoParameters(
	VGC_DRM_HANDLE obj_handle, 
	VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, 
	VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params); 

    bool GetSublicenseIndex(
	VGC_DRM_HANDLE obj_handle, 
	uint8_t *p_index,
	uint32_t *p_length);

    bool SetSublicenseIndex(
	VGC_DRM_HANDLE obj_handle, 
	uint8_t *index,
	uint32_t length);

    bool AssignLicenseByIdentifier (
	VGC_DRM_HANDLE obj_handle, 
	const uint8_t *lic_identifier, 
	uint32_t length);
    
    bool Prepare (
	VGC_DRM_HANDLE obj_handle);

    bool Free(
	VGC_DRM_HANDLE obj_handle);
    
    bool GetStatus (
	VGC_DRM_HANDLE obj_handle, 
	uint32_t *status_flags, 
	uint32_t *reserved );

    bool SetChunksProperties(
	VGC_DRM_HANDLE obj_handle,
	VGC_DRM_CONTENT_CHUNKS_PARAMS* params);
    
    void SetNextObjectCaps(
	int num_op_required, 
	bool inplace_supported,
	uint32_t alignment,
	uint32_t granuality,
	uint32_t chunk_max_size,
	uint32_t chunk_min_size,
	bool    m_useIV);

    void SetNextDRMMode(int mode);

    void Start(void);
    void Stop(void);

    static void Init(void);
    static void Term(void);
    static DRM_SERVER &GetInstance();
    
private:
    static const int MAX_NUM_CLIENTS = 10;

    static DRM_SERVER s_instance;

#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS
    pthread_t m_server_thread;
    sem_t m_sync_sem; 
#endif
    int m_read_fd;
    int m_write_fd;

    int m_num_clients;
    bool m_is_running;

    DRM_CLIENT m_drm_clients[MAX_NUM_CLIENTS];
    
/* Next DRM object capabilites */
    int      m_num_op_required;
    bool     m_inplace_supported; 
    uint32_t m_alignment;
    uint32_t m_granuality;
    uint32_t m_min_chunk_size;
    uint32_t m_max_chunk_size;
    bool     m_useIV;
    int      m_drm_mode; /* according to DEFINEs in drm_sim_control.h */
/* End of 'Next DRM object capabilites'*/

    DRM_SERVER(void);
    virtual ~DRM_SERVER(void);
    

    enum MESSAGE_TYPE
    {
 	E_MESSAGE_TYPE_INVALID = 0,
	E_MESSAGE_TYPE_KILL,
	E_MESSAGE_TYPE_CREATE_OBJECT,
	E_MESSAGE_TYPE_DESTROY_OBJECT,
	E_MESSAGE_TYPE_OPERATE,
	E_MESSAGE_TYPE_SET_USER_DATA,
	E_MESSAGE_TYPE_GET_USER_DATA,
	E_MESSAGE_TYPE_SET_OPERATION_CALLBACK,
	E_MESSAGE_TYPE_SET_NOTIFY_CALLBACK,
	E_MESSAGE_TYPE_GET_CRYPTO_PARAMS,
	E_MESSAGE_TYPE_SET_SUBLICENSE,
	E_MESSAGE_TYPE_GET_SUBLICENSE,  	
	E_MESSAGE_TYPE_ASSIGN_LICENSE_BY_IDENTIFIER,
	E_MESSAGE_TYPE_PREPARE,
	E_MESSAGE_TYPE_FREE,
	E_MESSAGE_TYPE_GET_STATUS,
	E_MESSAGE_TYPE_SET_CHUNK_PROPERTIES,
	E_MESSAGE_TYPE_LAST
    };

    struct CREATE_OBJECT_PARAMS
    {
	VGC_DRM_HANDLE *p_handle; /* Out param */
	bool  *p_res; /* Out param */
    };

    struct DESTROY_OBJECT_PARAMS
    {
	VGC_DRM_HANDLE handle;
	bool  *p_res; /* Out param */
    };


    struct OPERATE_PARAMS
    {
	VGC_DRM_HANDLE handle; 
	const uint8_t* src;
	uint8_t* inter;
	uint8_t* dest;
	uint32_t length; 
	uint32_t cookie;
    };
    
    struct SET_NOTIFY_CB_PARAMS
    {
	VGC_DRM_HANDLE handle;
	VGC_DRM_ClientNotify *cb;
	bool *p_res;
    };

    struct SET_OPERATION_CB_PARAMS
    {
	VGC_DRM_HANDLE handle;
	VGC_DRM_CONTENT_OperationNotify *cb;
	bool *p_res;
    };

    struct GET_CRYPTO_PARAMS
    {
	VGC_DRM_HANDLE handle;
	VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params;
	VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params;
	bool *p_res;
    };

    struct GET_SUBLICENSE_PARAMS
    {
	VGC_DRM_HANDLE handle;
	uint8_t *p_index;
	uint32_t *p_length;
	bool *p_res;
    };

    struct SET_SUBLICENSE_PARAMS
    {
	VGC_DRM_HANDLE handle;
	uint8_t index[64];
	uint32_t length;
	bool *p_res;
    };  

    struct ASSIGN_LICENSE_PARAMS
    {
	VGC_DRM_HANDLE handle;
	const uint8_t *lic_identifier; 
	uint32_t length;
	bool *p_res;
    };

    struct PREPARE_PARAMS
    {
	VGC_DRM_HANDLE handle;
    };
    
    struct FREE_PARAMS
    {
	VGC_DRM_HANDLE handle;
    };

    struct GET_STATUS_PARAMS
    {
	VGC_DRM_HANDLE handle;
	uint32_t *status_flags;  /* out param */
	uint32_t *reserved; /* out param */
    };

    struct SET_USER_DATA_PARAMS
    {
	VGC_DRM_HANDLE handle;
	uint32_t user_data;
    };

    struct GET_USER_DATA_PARAMS
    {
	VGC_DRM_HANDLE handle;
	uint32_t *p_user_data;
    };

    struct SET_CHUNK_PROPERTIES_PARAMS
    {
	VGC_DRM_HANDLE handle;
	VGC_DRM_CONTENT_CHUNKS_PARAMS* params;
    };
    
    struct MESSAGE
    {
	MESSAGE_TYPE type;
	bool sync;
	union
	{
	    CREATE_OBJECT_PARAMS create_object_params;
	    DESTROY_OBJECT_PARAMS destroy_object_params;
	    SET_NOTIFY_CB_PARAMS set_notify_cb_params;
	    SET_OPERATION_CB_PARAMS set_operation_cb_params;
	    OPERATE_PARAMS operate_params;
	    GET_CRYPTO_PARAMS get_crypto_params;
	    SET_SUBLICENSE_PARAMS set_sublicense_params;
	    GET_SUBLICENSE_PARAMS get_sublicense_params;
	    ASSIGN_LICENSE_PARAMS assign_license_params;
	    PREPARE_PARAMS prepare_params;
	    FREE_PARAMS free_params;
	    GET_STATUS_PARAMS get_status_params;
	    SET_USER_DATA_PARAMS set_user_data_params;
	    GET_USER_DATA_PARAMS get_user_data_params;
	    SET_CHUNK_PROPERTIES_PARAMS set_chunk_properties_params;
	} u;
    };

    inline void StartSync(void);
    inline void EndSync(void);
    
    bool GetClientByHandle(VGC_DRM_HANDLE handle, DRM_CLIENT **p_client);
    
    void WriteMessage(MESSAGE *p_message);
    void ProcessMessage(MESSAGE *p_message);

    static void *ServerThreadFunc(void *arg);
    static const char *MessageTypeToString(MESSAGE_TYPE type);


};
#endif /* __cplusplus */

#endif /* _DRM_SERVER_HPP_ */
