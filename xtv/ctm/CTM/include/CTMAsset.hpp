#ifndef _INCLUDE_CTMASSET_HPP_
#define _INCLUDE_CTMASSET_HPP_

#include "CTMSessionServant.hpp"
#include "CTMAssetComponent.hpp"

namespace CTM_NS {
    
 	/** @brief Executes the asset download state machine.
	*/
   class CTMAsset {
    public:
        CTMAsset(CTMSessionServant* session);
		void init();
        XSTATUS download(CTM_CONTENT_TYPE type);
		XSTATUS stop();
		XSTATUS stopped();
		XSTATUS started();
        XSTATUS complete(CTM_CONTENT_TYPE type, XI64 byteCount);
        XSTATUS failure(CTM_CONTENT_TYPE type, XSTATUS reason);
		XSTATUS progress(CTM_CONTENT_TYPE type, XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);
        XSTATUS close();
        
        CTMAssetComponent* typeToComponent(CTM_CONTENT_TYPE type);
    private:
        CTMSessionServant* session_;
        CTMIndexComponent indexComponent_;
        CTMMediaComponent mediaComponent_;
    };

}


#endif /* _INCLUDE_CTMASSET_HPP_ */
