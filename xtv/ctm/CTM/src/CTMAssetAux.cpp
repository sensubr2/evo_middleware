/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMAssetAux.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

CTMAssetComponent* CTMAsset::typeToComponent(CTM_CONTENT_TYPE type) {
	switch(type) {
	case E_CTM_CONTENT_TYPE_METADATA:
		return &indexComponent_;
	case E_CTM_CONTENT_TYPE_STREAM:
		return &mediaComponent_;
	default:
		break;
	}
	return 0;
}
