# Cloudlogger dependencies

* AWS SDK
* CURL
* ZLIB
* Openssl

```
cmake -DCMAKE_VERBOSE_MAKEFILE=1 \
      -DCMAKE_TOOLCHAIN_FILE=platform.cmake \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=<output dir> \
      -DCMAKE_FIND_ROOT_PATH=<output dir> \
      -DBUILD_SHARED_LIBS=OFF -S . -B <build dir>

make -j4 -C <build dir>
```

Please note `CMAKE_TOOLCHIN_FILE` is only required for cross compilation.
Refer to `code/BLD_KAON_BCM_72180_AARCH64_LINUX_BEIN_01/platform_cfg/linux/platform.cmake` for a sample


### PC Build

```
make -f Makefile.pc
```
