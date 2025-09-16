/* Next 2 lines must appear before ctm_common_int.h include, because it is used also by CTMEvent.hpp */
#include "ctm_ft_xdebug.h"
XDEBUG_DEFINE_FILE("CTMAsset.cpp", CTM_FT)

#include "ctm_common_int.h"

using namespace CTM_NS;

CTMAsset::CTMAsset( CTMSessionServant* session )
: session_(session), indexComponent_(session), mediaComponent_(session)
{

}

void CTMAsset::init() {
	mediaComponent_.init();
	indexComponent_.init();
}

XSTATUS CTMAsset::download(CTM_CONTENT_TYPE type)
{
    return typeToComponent(type)->download();
}

XSTATUS CTMAsset::complete(CTM_CONTENT_TYPE type, XI64 byteCount)
{
    return typeToComponent(type)->complete(byteCount);
}

XSTATUS CTMAsset::failure(CTM_CONTENT_TYPE type, XSTATUS reason)
{
    return typeToComponent(type)->failure(reason);
}

XSTATUS CTMAsset::progress(CTM_CONTENT_TYPE type, XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes)
{
	return typeToComponent(type)->progress(monitorId, byteCount, timeStamp, totalFileBytes);
}

XSTATUS CTMAsset::close()
{
    XSTATUS idxStatus = indexComponent_.close();
    XSTATUS mediaStatus = mediaComponent_.close();

	return (XSTATUS_OK == idxStatus ? mediaStatus : idxStatus);
}

XSTATUS CTMAsset::stop()
{
	XSTATUS idxStatus = indexComponent_.stop();
	XSTATUS mediaStatus = mediaComponent_.stop();

	return (XSTATUS_OK == idxStatus ? mediaStatus : idxStatus);
}

XSTATUS CTMAsset::stopped()
{
	XSTATUS idxStatus = indexComponent_.stopped();
	XSTATUS mediaStatus = mediaComponent_.stopped();

	return (XSTATUS_OK == idxStatus ? mediaStatus : idxStatus);
}

XSTATUS CTMAsset::started()
{
	XSTATUS idxStatus = indexComponent_.started();
	XSTATUS mediaStatus = mediaComponent_.started();

	return (XSTATUS_OK == idxStatus ? mediaStatus : idxStatus);
}
