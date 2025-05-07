#############################################################################
#  Copyright (c) NDS Limited 2009
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################


#COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/maliMBASceneDemo.cpp
#COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/malitriangledemo.cpp

COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/intel/platform_context.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/templates/string.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/file_system.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/file_system_union.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/object.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/membase.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/object_monitor.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/linux_compatible/linux_timer.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/libc_compatible/libc_file_system.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/libc_compatible/libc_input_stream.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/libc_compatible/libc_output_stream.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/opengl2.0/opengl20_buffer.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/opengl2.0/opengl20_context.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/opengl2.0/opengl20_program.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/opengl2.0/opengl20_shader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/opengl2.0/opengl20_texture2d.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/opengl2.0/opengl20_texture_cube.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/graphics/common/build_mipmaps.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/exceptions/exception.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/exceptions/filenotfoundexception.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/exceptions/glexception.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/exceptions/ioexception.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/exceptions/notsupportedexception.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/animation.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/attribute.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/attribute_container_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/bezier_controller.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/bitmap2d_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/camera_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/constant_controller.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/geometry_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/keyframed_controller.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/light_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/linear_controller.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/material_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/node_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/program_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/proxy.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/scene_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/shader_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/texture2d_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/texturecube_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/text_asset.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/transformation.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/etc_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/jpeg_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/mba_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/png_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/program_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/shader_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/texture_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/assets/loaders/text_loader.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/linux_compatible/linux_timer.cpp
COMPONENT_C_FILES +=$(SOURCE_OFFSET)3d/maliuiengine/mde_library/src/system/intel/intellinux_system.cpp
###################
# End of Makefile #
###################
