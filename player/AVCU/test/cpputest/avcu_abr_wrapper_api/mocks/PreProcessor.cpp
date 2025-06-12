#include "CppUTestExt/MockSupport.h"

#include "abr_wrapper_pre_processor.hpp"

using namespace AbrWrapper;

PreProcessor::PreProcessor(uint32_t avcu_session, WorkerController * p_worker_controller)
{
    mock("pp").actualCall("PreProcessor");
}

PreProcessor::~PreProcessor()
{
    mock("pp").actualCall("~PreProcessor");
}

int PreProcessor::handle_pre_process(
        ABR_SESSION session,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        const unsigned char *const sourceData,
        unsigned char *const intermediateBuffer,
        unsigned char *const destinationBuffer,
        const unsigned long dataLength,
        ABR_PREPROCESS_RESULT *const result)
{
    return mock("pp").actualCall("handle_pre_process")
        .returnIntValueOrDefault(0);
}

ABR_LICENSE_ACQUISITION_STATUS PreProcessor::handle_license_acquistion(
        ABR_SESSION session,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        int numberOfPreProcessInfo)
{
    return static_cast<ABR_LICENSE_ACQUISITION_STATUS>(mock("pp").actualCall("handle_license_acquisition")
        .returnIntValueOrDefault(ABR_LICENSE_ACQUISITION_NOT_NEEDED));
}

ABR_LICENSE_ACQUISITION_STATUS PreProcessor::handle_license_acquistion_for_download(
        ABR_SESSION session,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        int numberOfPreProcessInfo)
{
    return static_cast<ABR_LICENSE_ACQUISITION_STATUS>(mock("pp").actualCall("handle_license_acquistion_for_download")
        .returnIntValueOrDefault(ABR_LICENSE_ACQUISITION_NOT_NEEDED));
}

void PreProcessor::prepare_license_acquistion_request(
        ABR_SESSION session,
        const ABR_PREPROCESS_INFO *const preProcessInfo,
        int numberOfPreProcessInfo)
{
    mock("pp").actualCall("prepare_license_acquistion_request");
}

void PreProcessor::handle_license_acquistion()
{
    mock("pp").actualCall("handle_license_acquisition NULL");
}

void PreProcessor::handle_eof_for_download(EofHandledCb cb)
{
    mock("pp").actualCall("handle_eof_for_download");
}

void PreProcessor::handle_eof_for_download()
{
    mock("pp").actualCall("handle_eof_for_download NULL");
}


