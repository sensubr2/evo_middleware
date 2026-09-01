#!/bin/bash

set -e  ## make the script to abort on any failure
set -o pipefail # make any pipe subcommand fail the overall pipe status


ARTIFACTORY04_URL="https://artifactory04.engit.synamedia.com/artifactory"
SNAPSHOT_NAME="iris-gen-snapshot-local-bgl"

if [ -f "${IRIS_IMPL_DIR}/config/projects/${CUSTOMER}/${TARGET}/iris_library.cfg.override" ]; then
    CONFIG_FILE="config/projects/${CUSTOMER}/${TARGET}/iris_library.cfg.override"
else
    CONFIG_FILE="config/iris_library.cfg"
fi

REL_TAG_FILE="version.txt"
declare -A CONFIG_KEY


function print_step_header() {
    MESSAGE="${1}"

    echo ""
    echo "********************************************************************************"
    echo "${MESSAGE}"
    echo "********************************************************************************"
}

function resolve_deps_steps() {
cat <<EOF

To load 'iris-plugin' dependency, please follow below steps
 => clone 'iris_client_plugin' branch of 'dai-sdk' git repo
        git clone -b iris_client_plugin "ssh://<user>@gerrit-bgl01.synamedia.com:29418/dai-sdk"
 => build for the required evolution target platform
        export IRIS_SDK_BUILD_UTILS=YES
        export IRIS_SDK_BUILD_VARIANT="CLIENT_AND_PLUGIN"
        export DELIVERY_PATH=/ws/<username>/iris_lib_package ## Give the full path where the Iris SDK should be copied.##
        ./build_release.sh -r -bt all -t ASTRO_DMT4 -d
 => copy contents of 'output-iris-plugins' to 'deps/iris-plugin'
        rm -rf <evo_repo_path>/code/evo_middleware/Iris/iris-wrapper-evo/deps/iris-plugin
        cp -rf output-iris-plugins <evo_repo_path>/code/evo_middleware/Iris/iris-wrapper-evo/deps/iris-plugin

To load 'iris-client-sdk' dependency, please follow below steps
 => clone 'iris_client_sdk' branch of 'dai-sdk' git repo
        git clone -b iris_client_sdk "ssh://<user>@gerrit-bgl01.synamedia.com:29418/dai-sdk"
 => build for the required evolution target platform
        unset IRIS_SDK_BUILD_UTILS
        export IRIS_SDK_BUILD_VARIANT="CLIENT_AND_PLUGIN"
        export DELIVERY_PATH=/ws/<username>/iris_lib_package ## Give the full path where the Iris SDK should be copied.##
        ./build_release.sh -r -bt all -t ASTRO_DMT4 -d
 => copy contents of 'output-iris-client-sdk' to 'deps/iris-client-sdk'
        rm -rf <evo_repo_path>/code/evo_middleware/Iris/iris-wrapper-evo/deps/iris-client-sdk
        cp -rf output-iris-client-sdk <evo_repo_path>/code/evo_middleware/Iris/iris-wrapper-evo/deps/iris-client-sdk

EOF

}

error_exit() {
  echo "ERROR: $1"
  resolve_deps_steps
  exit 1
}

function read_config_value() {
    file_path=${1}
    # Read and parse the config file
    while IFS="=" read -r key value; do
        if [ -n "$key" ]; then
            key=$(echo "$key" | tr '[:upper:]' '[:lower:]')  # Convert to lowercase
            value=$(echo "$value" | tr -d "'\"")             # Remove quotes if present
            CONFIG_KEY[$key]=$value
            if [ ! -n "$value" ]; then
                if [[  ${CONFIG_FILE} == *"iris_library.cfg.override" ]]; then
                    # Read missing tag information from default library config file
                    CONFIG_KEY[$key]=$(grep $(echo "$key" | tr '[:lower:]' '[:upper:]') ${IRIS_IMPL_DIR}/config/iris_library.cfg | awk -F '=' '{print $2}' | tr -d '[:space:]')
                    if [ ! -n "${CONFIG_KEY[$key]}" ]; then
                        error_exit "$(echo "$key" | tr '[:lower:]' '[:upper:]') info is not available in default iris_library.cfg"
                    fi
                else
                    error_exit "$(echo "$key" | tr '[:lower:]' '[:upper:]') info is not available in default iris_library.cfg"
                fi
            fi
        fi
    done < "$file_path"
}

function check_artifact() {
    DEST_DIR_NAME="${1}"
    IRIS_LIB_TAG="${2}"

    print_step_header "Checking artifact  ${DEST_DIR_NAME} ${IRIS_LIB_TAG} ${RELEASE_TYPE}"

    print_step_header "VSTB_PROFILE = $VSTB_PROFILE"

    if [ "$VSTB_PROFILE" = "on" ]; then
        TARBALL_URL="${ARTIFACTORY04_URL}/${SNAPSHOT_NAME}/${DEST_DIR_NAME}/${RELEASE_TYPE}/vSTB/LINUX_VSTB_X86_32BIT/${IRIS_LIB_TAG}/"
    else
        TARBALL_URL="${ARTIFACTORY04_URL}/${SNAPSHOT_NAME}/${DEST_DIR_NAME}/${RELEASE_TYPE}/${CUSTOMER}/${TARGET}/${IRIS_LIB_TAG}/"
    fi
        
    REL_TAG="${RELEASE_TYPE}/${CUSTOMER}/${TARGET}/${IRIS_LIB_TAG}"

    print_step_header "$TARBALL_URL"

    file_list_in_url=$(curl -s "${TARBALL_URL}")
    output_file=$(echo "${file_list_in_url}" | grep -o -m 1 "${DEST_DIR_NAME}.*\.tar\.gz" | awk -F'>' '{print $2}')
    print_step_header "Checking artifact  ${TARBALL_URL}${output_file}"
    mkdir ${DEST_DIR_NAME}
    wget ${TARBALL_URL}${output_file}
    if [ $? -eq 0 ]; then
        echo "Download succeeded."
        tar -xf ${output_file} -C ${DEST_DIR_NAME}
        if [ $? -eq 0 ]; then
            echo "Untar succeeded."
            echo ${DEST_DIR_NAME}=${REL_TAG} >> ${REL_TAG_FILE}
        else
            echo "Untar failed."
        fi
        rm -rf ./${output_file}
    else
        rm -rf ./${output_file}*
        error_exit "Download failed"
    fi
}


### main() ###

download_needed=1

echo ""
if [ ! -n "${IRIS_IMPL_DIR}" ]; then
    echo "WARN: 'IRIS_IMPL_DIR' not set, using current dir $(pwd) as root"
    IRIS_IMPL_DIR="$(pwd)"
fi


print_step_header "config file :  ${IRIS_IMPL_DIR}/$CONFIG_FILE"


# Check if the config file exists
if [ ! -f "${IRIS_IMPL_DIR}/$CONFIG_FILE" ]; then
    echo "Config file CONFIG_FILE not found.${IRIS_IMPL_DIR}/${CONFIG_FILE}"
    exit 1
fi

# Read config release tag from config and form release tag specific to board type
read_config_value "${IRIS_IMPL_DIR}/$CONFIG_FILE"
print_step_header "config IRIS-CLIENT-SDK-TAG: ${CONFIG_KEY[iris_client_sdk_tag]}"
print_step_header "config IRIS-PLUGIN-TAG: ${CONFIG_KEY[iris_plugin_tag]}"
print_step_header "config RELEASE_TYPE: ${CONFIG_KEY[release_type]}"

RELEASE_TYPE="${CONFIG_KEY[release_type]}"

if [ "$RELEASE_TYPE" = "Local" ] || [ "$RELEASE_TYPE" = "local" ] ; then
    if [ -e "${IRIS_IMPL_DIR}/deps/version.txt" ]; then
        rm "${IRIS_IMPL_DIR}/deps/version.txt"
    fi
    print_step_header "Build with Local library won't donwload from artifacoty"
    exit 0
fi

# Function to extract version number
extract_version() {
    # Usage: extract_version "TAG_STRING"
    result=$(echo "$1" | awk -F'_' '{print $(NF-2)}')
    echo "$result"
}

# Extract versions
IRIS_PLUGIN_VERSION=$(extract_version "${CONFIG_KEY[iris_plugin_tag]}")
IRIS_CLIENT_SDK_VERSION=$(extract_version "${CONFIG_KEY[iris_client_sdk_tag]}")

# Check IRIS_HYBRID_MODE is set to "used"
if [ "$IRIS_HYBRID_MODE" = "used" ]; then
    COMBINED_VERSION="IP_ICL_${IRIS_CLIENT_SDK_VERSION}_IPL_${IRIS_PLUGIN_VERSION}"
else
    COMBINED_VERSION="ICL_${IRIS_CLIENT_SDK_VERSION}_IPL_${IRIS_PLUGIN_VERSION}"
fi

REL_SDK_TAG="${RELEASE_TYPE}/${CUSTOMER}/${TARGET}/$COMBINED_VERSION"
echo "REL_SDK_TAG :  $REL_SDK_TAG"

print_step_header "Checking 'deps' directory"
if [ -d "${IRIS_IMPL_DIR}/deps" ]; then
    if [ -e "${IRIS_IMPL_DIR}/deps/version.txt" ]; then

#       Read current downloaded release tag from version.txt file
        read_config_value "${IRIS_IMPL_DIR}/deps/version.txt"
        print_step_header "Client library exist ${CONFIG_KEY[iris-sdk]}"

        if [ ${CONFIG_KEY[iris-sdk]} = "$REL_SDK_TAG" ]; then
                echo "${DEST_DIR_NAME} Release tag ${COMBINED_VERSION} is already present "
                download_needed=0
        fi
    else
        print_step_header "version file is missing, Downloading again"
    fi
fi


if [ "${download_needed}" -eq 1 ]; then
print_step_header "No Suitable download for current build, So Downloading release tar"
print_step_header "creating new folder"
rm -rf "${IRIS_IMPL_DIR}/deps"
mkdir "${IRIS_IMPL_DIR}/deps"

cd ${IRIS_IMPL_DIR}/deps
check_artifact "iris-sdk" $COMBINED_VERSION
fi
