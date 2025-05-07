#include <string.h>
#include <setjmp.h>
#include <assert.h>

#include "stdafx.h"
#include "py_arg.hpp"

#include "type.h"
#include "apitype.h"
#include "hditype.h"
#include "hdinvram.h"
#include "apinvram.h"
#include "core_env.h"

using namespace boost::python;
using namespace std;

static ULONG area_index = 0;
static jmp_buf buf;
static NVM_FILE_EXT validation_area;

extern ULONG f_nvram_top;
extern ULONG f_nvm_key;
extern ULONG f_nvm_key_checksum;
extern ULONG f_nvm_file_start;
extern ULONG f_core_area_checksum;
extern ULONG f_nvm_used;
extern NVM_FILE_EXT f_common_nvm_file_ext[MAX_NVRAM_AREA_TYPE];

extern HDI_STATUS HDIAllocateNvram(ULONG length);
extern void HDIDeAllocateNvram();

struct NvmFileHeaderValidationArea
{
    void setStart(wstring start)
    {
        validation_area.start = py_arg(start);
    }

    void setSize(wstring size)
    {
        validation_area.size = py_arg(size);
        f_nvram_top          = validation_area.size;
        CORESetNumNvramBytesXt(validation_area.size);
        HDIAllocateNvram(validation_area.size);
    }
};

struct NvmSetSize
{
    void setSize(wstring size)
    {
        validation_area.size = py_arg(size);
        f_nvram_top          = validation_area.size;
        CORESetNumNvramBytesXt(validation_area.size);
        HDIAllocateNvram(validation_area.size);
    }
};

struct NvmFileHeaderSet
{
    void WriteSignature(wstring signature)
    {
        STATUS status;
        ULONG  nvm_signature = py_arg(signature);
        status = BMOCK_NVM_WriteSignatureCheckSum(nvm_signature);
    }

    void WriteNvmFileStart(wstring filestart)
    {
        STATUS status;
        ULONG  nvm_file_start = py_arg(filestart);
        status = BMOCK_NVM_WriteNvram(NVM_FILE_START_OFFSET_EXT, sizeof(nvm_file_start), (UBYTE *)&nvm_file_start);
    }

    void WriteCoreAreaChecksum(wstring coreareachecksum)
    {
        STATUS status;
        ULONG  core_area_chksum = py_arg(coreareachecksum);
        status = BMOCK_NVM_WriteNvram(CORE_AREA_CHECKSUM_OFFSET_EXT, sizeof(core_area_chksum), (UBYTE *)&core_area_chksum);
    }
};

struct NvmFileCatalogSet
{
    void setStart(wstring start)
    {
        validation_area.start = py_arg(start);
        f_common_nvm_file_ext[area_index].start = validation_area.start;
    }

    void setSize(wstring size)
    {
        validation_area.size = py_arg(size);
        f_common_nvm_file_ext[area_index].size  = validation_area.size;
        f_nvm_used +=  validation_area.size;
    }

    void setChecksum(wstring checksum)
    {
        validation_area.checksum = py_arg(checksum);
        f_common_nvm_file_ext[area_index].checksum  = validation_area.checksum;
        BMOCK_NVM_StoreCommonNvmFile((NVRAM_AREA_TYPE)area_index, TRUE);
        area_index++;
    }
};

struct NvramInitializationSequence
{
    string NvmInitStatus()
    {
        CORE_InitNvramManager();
        return("OK");
    }
};

struct NvmComponentRequest
{
    STATUS status;
    BOOLEAN corruption_status;

    void RequestNvramForComponentIndexWithSize(wstring idx, wstring size)
    {
        ULONG index      = 0;
        ULONG comp_size  = 0;

        index      = py_arg(idx);
        comp_size  = py_arg(size);

        status = CORE_RequestNvram((NVRAM_AREA_TYPE)index, comp_size);
        APIGetNvmManagerCorruptionStatus((NVRAM_AREA_TYPE)index, &corruption_status);
    }

    string IsComponentValid()
    {
        switch (status)
        {
            case OK:
                return("OK");

            case NOT_OK:
                return ("NOT_OK");

            case ILLEGAL_PARAMETER:
            default:
                return ("ILLEGAL_PARAMETER");
        }
    }

    string IsCorruptionStatusSet()
    {
        return( (TRUE == corruption_status)?"CORRUPTED":"UNCORRUPTED" );
    }
};

struct LoadNvramManager
{
    void SetCompIndexWithStartAddrSizeChecksum (wstring comp_idx, wstring start_addr, wstring size, wstring checksum)
    {
        ULONG area_type = 0;

        area_type                                  = py_arg(comp_idx);
        f_common_nvm_file_ext[area_type].start     = py_arg(start_addr);
        f_common_nvm_file_ext[area_type].size      = py_arg(size);
        f_common_nvm_file_ext[area_type].checksum  = py_arg(checksum); 

        f_nvm_used = f_common_nvm_file_ext[area_type].start + 
                    (f_common_nvm_file_ext[area_type].size & NVM_CLEAR_CORRUPTION_BIT);

        BMOCK_NVM_StoreCommonNvmFile((NVRAM_AREA_TYPE)area_type, TRUE);
    }
};

struct NvramHeaderQuery
{
    list result;

    list query()
    {
        return (build_list());
    }

    list build_list()
    {

        using boost::python::make_tuple;

        UBYTE comp_idx = 1; /* comp idx zero is for unused component */

        for (comp_idx  = 1; comp_idx < MAX_NVRAM_AREA_TYPE; comp_idx++)
        {
            result.append(make_tuple( make_tuple("comp name" , BMOCK_NVM_GetCompName(comp_idx)),
                                      make_tuple("start addr", BMOCK_NVM_GetCompStartAddr(comp_idx)),
                                      make_tuple("comp size" , BMOCK_NVM_GetCompSize(comp_idx)),
                                      make_tuple("nvm used"  , BMOCK_NVM_GetNvmUsed())
                                    )
                         );
        }

        return (result);
    }
};

struct WidgetRenders {
    void CreatePage(wstring wikitest, wstring htmltext)
    {
    }
};


BOOST_PYTHON_MODULE(fixtures)
{
    class_<NvmFileHeaderValidationArea>("NvmFileHeaderValidationArea")
        .def("setStart", &NvmFileHeaderValidationArea::setStart)
        .def("setSize" , &NvmFileHeaderValidationArea::setSize)
        ;

    class_<NvmSetSize>("NvmSetSize")
        .def("setSize", &NvmSetSize::setSize)
        ;

    class_<NvmFileHeaderSet>("NvmFileHeaderSet")
        .def("setSignature",        &NvmFileHeaderSet::WriteSignature)
        .def("setNvmFileStart",     &NvmFileHeaderSet::WriteNvmFileStart)
        .def("setCoreAreaChecksum", &NvmFileHeaderSet::WriteCoreAreaChecksum)
        ;

    class_<NvmFileCatalogSet>("NvmFileCatalogSet")
        .def("setStart",    &NvmFileCatalogSet::setStart)
        .def("setSize",     &NvmFileCatalogSet::setSize)
        .def("setChecksum", &NvmFileCatalogSet::setChecksum)
        ;


    class_<NvramInitializationSequence>("NvramInitializationSequence")
        .def("NvmInitStatus",    &NvramInitializationSequence::NvmInitStatus)
        ;

    class_<NvramHeaderQuery, NvramHeaderQuery*>("NvramHeaderQuery")
        .def("query",       &NvramHeaderQuery::query)
        .def("build_list",  &NvramHeaderQuery::build_list)
        ;

    class_<NvmComponentRequest>("NvmComponentRequest")
        .def("RequestNvramForComponentIndexWithSize",   &NvmComponentRequest::RequestNvramForComponentIndexWithSize)
        .def("IsComponentValid",                        &NvmComponentRequest::IsComponentValid)
        .def("IsCorruptionStatusSet",                   &NvmComponentRequest::IsCorruptionStatusSet )
        ;


    class_<LoadNvramManager>("LoadNvramManager")
        .def("SetCompIndexWithStartAddrSizeChecksum", &LoadNvramManager::SetCompIndexWithStartAddrSizeChecksum)
        ;

    class_<WidgetRenders>("WidgetRenders")
        .def("CreatePage", &WidgetRenders::CreatePage)
        ;

 }
