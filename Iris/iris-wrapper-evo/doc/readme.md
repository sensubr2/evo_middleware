IRIS-IMPL Component for EVOLUTION
========================================
IRIS-IMPL  component provides IRIS-SDK MPL (Middleware Porting Layer)
implementation for EVOLUTION middleware.

- [IRIS-IMPL Component for EVOLUTION](#iris-impl-evo-component-for-evolution)
  - [How to Build and Run Component Unit Test](#how-to-build-and-run-component-unit-test)
  - [IRIS-SDK 2.0 development playback](#iris-sdk-20-development-playback)
  - [IRIS-SDK 2.0 Feature Defines and Environment Variables](#iris-sdk-20-feature-defines-and-environment-variables)
  - [iris-impl directory structure](#iris-impl-evo-directory-structure)
  - [Design Documents](#design-documents)
  - [End Of Line Normalization](#end-of-line-normalization)


How to Build and Run Component Unit Test
----------------------------------------
* To build and run component unit test on 64bit target,
  ```
  time ./build-unit-test.sh -t LINUX_PC_X86_64BIT
  ```

* To run a particular test,
  ```
  # only build without run
  time ./build-unit-test.sh -nt -t LINUX_PC_X86_64BIT
  ```
  ```
  # run single test
  cd output_ct_LINUX_PC_X86_64BIT/iris-wrapper-evo/
  time ./iris-wrapper-evo-test --test-name 'IRISWRAP_TEST_S01_T01_InitTermPositiveCase'
  ```

* To run a particular suite,
  ```
  # only build without run
  time ./build-unit-test.sh -nt -t LINUX_PC_X86_64BIT
  ```
  ```
  # run single suite
  cd output_ct_LINUX_PC_X86_64BIT/iris-wrapper-evo/
  time ./iris-wrapper-evo-test --suite-name 'IRISWRAP_Suite01_InitTerm'
  ```

* To get GCOV code coverage report,
  ```
  time ./build-unit-test.sh -t LINUX_PC_X86_64BIT --clean --gcov
  ```

* To run the test under GDB (for analyzing coredump),
  ```
  time ./build-unit-test.sh -t LINUX_PC_X86_64BIT --gdb
  ```

* To build and run component unit test on 32bit target,
  ```
  time ./build-unit-test.sh -t LINUX_PC_32BIT
  ```


IRIS-SDK 2.0 development playback
---------------------------------
* To get IRIS Client SDK 2.0 source code and build for doing development, please
  follow below steps
  * create a main directory for the code
    ```
    mkdir iris-sdk-evo
    cd iris-sdk-evo
    ```
  * clone 'dai-sdk' git repo 'iris_main' branch which contains IRIS 2.0 code
    ```
    time git clone -b iris_main "ssh://pchenthi@gerrit-bgl01.synamedia.com:29418/dai-sdk" iris-sdk
    cd ..
    ```
  * Get 'AstroEVO' or 'AstroIVP' code using repo manifest 'iris_sdk.xml' which
    includes 'iris-wrapper-evo' component
    ```
    ### Astro EVO
    mkdir AstroEVO
    cd AstroEVO
    repo init -u ssh://gerrit-bgl01.synamedia.com:29418/manifest -b astro -m iris_sdk.xml
    repo sync -c
    ```
    ```
    ### Astro IVP
    mkdir AstroIVP
    cd AstroIVP
    repo init -u ssh://gerrit-bgl01.synamedia.com:29418/manifest -b ivp_astro -m iris_sdk.xml
    repo sync -c
    ```
    ```
    cd ..
    ```
  * Build IRIS-SDK library and copy to 'dai-sdk-evo' directory using current
    procedure (NOTE: this procedure is expected to change in future)
    ```
    cd iris-sdk
    ./build_release.sh -c -r -t <DAI_TARGET> -bt all -o output-dai-sdk-evo
    ```
    ```
    ### for Astro EVO platforms
    cp -rf output-dai-sdk-evo/* ../AstroEVO/code/dai-sdk-evo/
    ```
    ```
    ### for Astro IVP platforms
    cp -rf output-dai-sdk-evo/* ../AstroIVP/code/dai-sdk-evo/
    ```
    ```
    cd ..
    ```
  * Build EVOLUTION using existing procedure documented in below pages but with
    additional export 'IRIS_SDK=on'
    * https://confluence01.engit.synamedia.com/display/IP/DAI-SDK-EVO
    * https://confluence01.engit.synamedia.com/display/IP/DAI-SDK-IVP
    ```
    export IRIS_SDK=on
    export IRIS_SDK_BUILD_TYPE="release_dbg"
    ```
    ```
    ### example build for DMT5 SAMv2
    cd AstroEVO/code/build_system
    ./make_mor release aophysb2 EPG_TARGET=73565 COMPDEV=used NONTS=off APP=epg HTTP_CURL=off ASTRO_NFS_MOUNT=on
    ```


IRIS-SDK 2.0 Feature Defines and Environment Variables
------------------------------------------------------
Since MPL interface is heavily changed in IRIS-SDK 2.0 and we should not block
further releases to existing Astro EVO and IVP 'DAI_SDK' integrated platforms,
development of IRIS 2.0 will be done under new
  * export 'IRIS_SDK=on' and
  * feature define 'IRIS_CLINET'

To know how this export and feature define are used, refer below commit
  * https://gerrit-bgl01.synamedia.com/c/projects/+/99018

Existing Astro projects will continue to use 'DAI_SDK=on' until development of
IRIS 2.0 is fully completed. Once IRIS 2.0 ready, 'DAI_SDK' and its associated
code not used for 'IRIS_SDK' will be cleaned up.


iris-impl directory structure
------------------------------------
https://confluence01.engit.synamedia.com/display/IP/IRIS+WRAPPER+Folder+Structure


Design Documents
----------------


End Of Line Normalization
-------------------------
To avoid confusion that arises due to files ending up with mixture of unix line
ending LF \n and windows line ending CRLF \r\n, end of line normalization option
provided by git is enabled for this component. This ensures that all source
files under this component component directory are checked-in with unix line
ending only.

To understand more, see .gitattributes file present in root directory of this
component and refer git documentation at https://git-scm.com/docs/gitattributes.

Below are some useful commands related to EOL normalization,

* To see current line ending of all files inside current directory, execute
  below command
  ```
  find . -type f -exec file {} \;
  ```
* To manually force re-normalization, execute below command from root directory
  ```
  git add --renormalize .
  ```
* To reload all files from git repo with checked-in line ending, execute below
  command from root directory
  ```
  git rm -rf --cached .
  git reset --hard HEAD
  ```


Procedure to download IRIS client and Plugin library
----------------------------------------------------

To download from artifacory server :
------------------------------------

1. Need to create release tag for IRIS client sdk and plugin
2. Release tar ball has to upload to artifactory server
3. Update the release tag in iris-wrapper-evo/iris_library.cfg

    e.g
    IRIS_CLIENT_SDK_TAG=IRIS_CLIENT_SDK_V1.0.0_AC23.3.4_22AUG23
    IRIS_PLUGIN_TAG=IRIS_PLUGIN_V1.0.0_AC23.3.4_22AUG23
    RELEASE_TYPE=Internal


To work with Local client and plugin library :
----------------------------------------------

1.Mark release type as Local in iris-wrapper-evo/iris_library.cfg
as below

    e.g
    RELEASE_TYPE=Local

2. In this case, need to build client and plugin and copy in
iris-wrapper-evo/deps folder manually

