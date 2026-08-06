    include_directories(
        # Hardcopy stub headers for this L2 test (swconfig.h, stropts.h)
        ${TEST_FILE_OFFSET}

        # HDI_CDI_SHIM_2_0 component include directories
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/common/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/debug/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/decoders/audio/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/decoders/video/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/demux/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/dvbci/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/frontend/cable/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/frontend/satellite/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/frontend/terrestrial/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/frontend/ip/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/memory/contigmem/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/userio/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/audiooutputs/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/avmixer/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/avoutlet/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/denc/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/vbi/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/scart/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/analog/rfmod/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/spdif/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/hdmi/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/outputs/digital/digitaloutlet/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/graphics/blender/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/graphics/surface/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/graphics/viewport/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/clocksync/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/env/temperaturesensor/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/env/rtc/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/communications/modem/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/features/panorama/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/features/watermark/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/transcoders/encoders/video/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/transcoders/encoders/audio/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/transcoders/muxer/inc

        # HDI4 interface headers (type.h, hditype.h, hdidrive.h, hdisys.h, hdicore.h, hdivideo.h)
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC

        # XTV types (xtvtypes.h and xi64api.h via xtvser_inc_comp/mor)
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xinc
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor

        # CDI interface headers (ioctl_magic.h referenced via CDI_IOCTL_DEFINITIONS).
        # Must come before core/core_4_0/include/ so that the rtc.h stub in
        # ${TEST_FILE_OFFSET} can use #include_next to reach HAL/CDI/include/rtc.h.
        ${INC_FILE_OFFSET}/evo_middleware/HAL/CDI/include

        # Core API and core_4_0 headers (required by core_4_0CommonMock.h)
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/servmon/code/
        ${INC_FILE_OFFSET}/evo_middleware/core/parambag/inc/

        # ucos_wrap OS interface headers (ucos.h)
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc

        # FOS headers (nds/xsystem_mode.h)
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC

        # CDI proxy headers (cdi_proxy.h)
        ${INC_FILE_OFFSET}/evo_middleware/HAL/cdi_proxy/inc

        # CDI verifier/glue API headers (cdi_glue_api.h)
        ${INC_FILE_OFFSET}/evo_middleware/security/verifier_api_comp

        # PANORAMA_AGENT headers (panorama_agent.h)
        ${INC_FILE_OFFSET}/evo_middleware/network/PANORAMA_AGENT/inc

        # IPC/System headers (ipcutil.h, apiipc.h, systemutil_*.h)
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipcutil/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipc/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/src/common/systemutil/libcomponents/zlib/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/src/common/systemutil/libcomponents/zlib/archives/inc/

        # CASM headers (apicagen.h, apicaprv.h)
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/app/code/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/internal/inc/

        # Storage/SDBM/LPS engine headers
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/flash/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include/

        # EPG engine headers (svmevent.h etc.)
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/dc_utils/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/appbase/

        # GSA/VGV metadata headers
        ${INC_FILE_OFFSET}/evo_middleware/metadata/gsa/inc/
        ${INC_FILE_OFFSET}/VGV/inc/

        # XTV export headers (apicontext.h, apisienq.h, etc.)
        ${INC_FILE_OFFSET}/evo_middleware/xtv/rcm/export/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvfs/export/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/include/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/xtvser/inc/

        # Mock headers for external OS dependency
        ${MOCK_FILE_OFFSET}/core_4_0
        ${MOCK_FILE_OFFSET}/ucos_wrap
        ${MOCK_FILE_OFFSET}/Graphics
        ${MOCK_FILE_OFFSET}/cmcf_evolution
        ${MOCK_FILE_OFFSET}/AppEngine
        ${MOCK_FILE_OFFSET}/AppManager
        ${MOCK_FILE_OFFSET}/storage_util
        ${MOCK_FILE_OFFSET}

        # Graphics component headers (required by GraphicsCommonMock.h)
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/client_api/include
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/services/include
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/davinci/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/legacy/include/

        # Empty header stubs
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}/storage_util/
        ${EMPTY_HEADERS_INC_OFFSET}
    )
