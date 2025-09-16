#ifndef _DRM_CLIENT_HPP__
#define _DRM_CLIENT_HPP__
#include <cstdio>
#include <cstdlib>
#ifdef __cplusplus
extern "C"{
#endif
#include "ms_vgc_drm_content.h"
#include "ms_vgc_drm.h"
#ifdef __cplusplus
}
#endif

class DRM_CLIENT
{
private:
    class DRM_CLIENT_STRATEGY
    {
    public:
	virtual void Operate(const uint8_t * src, uint8_t *dest, uint32_t length) = 0;
	virtual void GetSublicenseIndex(
	    uint8_t* p_index, 
	    uint32_t *p_length) = 0;
	
	virtual void SetSublicenseIndex(
	    uint8_t *index, 
	    uint32_t length) = 0;	

	virtual void Init();

	void SetDRMClient(DRM_CLIENT *p_drm_client);
    protected:
	DRM_CLIENT *m_p_drm_client;
	virtual ~DRM_CLIENT_STRATEGY();
    };

    class DRM_CLIENT_DEFAULT_STRATEGY: public DRM_CLIENT_STRATEGY
    {
    public:
	virtual void Operate(const uint8_t * src, uint8_t *dest, uint32_t length);
	virtual ~DRM_CLIENT_DEFAULT_STRATEGY();
	virtual void GetSublicenseIndex(
	    uint8_t* p_index, 
	    uint32_t *p_length);
	
	virtual void SetSublicenseIndex(
	    uint8_t *index, 
	    uint32_t length);	

    };

    class DRM_CLIENT_RECORD_STRATEGY: public DRM_CLIENT_STRATEGY
    {
    public:
	virtual void Operate(const uint8_t * src, uint8_t *dest, uint32_t length);
	virtual ~DRM_CLIENT_RECORD_STRATEGY();
	virtual void GetSublicenseIndex(
	    uint8_t* p_index, 
	    uint32_t *p_length);
	
	virtual void SetSublicenseIndex(
	    uint8_t *index, 
	    uint32_t length);	

	virtual void Init();

    private:
	uint8_t m_sublicense_index;
    };


    class DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY: public DRM_CLIENT_STRATEGY
    {
    public:
	virtual void Operate(const uint8_t * src, uint8_t *dest, uint32_t length);
	virtual ~DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY();
	virtual void GetSublicenseIndex(
	    uint8_t* p_index, 
	    uint32_t *p_length);
	
	virtual void SetSublicenseIndex(
	    uint8_t *index, 
	    uint32_t length);	

	virtual void Init();

    private:
	uint8_t  m_sublicense_index;
	uint32_t m_sublicense_index_range;
    };

    class DRM_CLIENT_PLAYBACK_STRATEGY: public DRM_CLIENT_STRATEGY
    {
    public:
	virtual void Operate(const uint8_t * src, uint8_t *dest, uint32_t length);
	virtual ~DRM_CLIENT_PLAYBACK_STRATEGY();
	virtual void GetSublicenseIndex(
	    uint8_t* p_index, 
	    uint32_t *p_length);
	
	virtual void SetSublicenseIndex(
	    uint8_t *index, 
	    uint32_t length);	
    private:
	uint8_t m_sublicense_index;

    };


public:
    void SetUserData(uint32_t user_data);
    void GetUserData(uint32_t *user_data);
    
    void Operate(const uint8_t * src, uint8_t *dest, uint32_t length);
    void SetOperationCallbcack(VGC_DRM_CONTENT_OperationNotify cb);
    void SetNotifyCallback(VGC_DRM_ClientNotify cb);
    
    void *GetOperationCallbcack(void);
    void *GetNotifyCallback(void);
    
    void GetSublicenseIndex(
	uint8_t* p_index, 
	uint32_t *p_length);
    
    void SetSublicenseIndex(
	uint8_t *index, 
	uint32_t length);
    

    void Configure(VGC_DRM_HANDLE handle);
    void Configure(VGC_DRM_HANDLE handle, int mode);
    void Unconfigure(void);
    bool IsConfigured(void);

    void Prepare(void);
    void Free(void);
    bool AssignLicenseByIdentifier(
	const uint8_t *lic_identifier, 
	uint32_t length);
    
    void GetStatus(
	uint32_t *status_flags,
	uint32_t *reserved);


private:
    bool m_is_configured;
    bool m_is_prepared;
    uint32_t m_user_data;
    VGC_DRM_CONTENT_OperationNotify *m_operation_callback;
    VGC_DRM_ClientNotify *m_notify_callback;

    VGC_DRM_HANDLE m_handle;

    uint8_t m_lic_identifier[65];
    uint32_t m_lic_identifier_length;

    uint8_t m_sub_index[64];
    uint32_t m_sub_length;
    uint32_t m_sub_index_current_length;
    bool     m_first_operation;

    uint32_t m_status_flags;

    DRM_CLIENT_STRATEGY                           *m_current_strategy;
    DRM_CLIENT_DEFAULT_STRATEGY                   m_default_srategy;
    DRM_CLIENT_RECORD_STRATEGY                    m_record_srategy;
    DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY   m_record_multiple_indices_srategy;
    DRM_CLIENT_PLAYBACK_STRATEGY                  m_playback_srategy;
    friend class DRM_CLIENT_STRATEGY;    
};


#endif /* _DRM_CLIENT_HPP__ */
