# Cloudlogger dependencies

* AWS SDK
* CURL
* ZLIB
* Openssl
* Boost::filesystem
* spdlog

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


### Build

###### help
```
make help

This makefile builds cloudlogger dependencies
Run command:
	`make <target>`

Example: To build for aophysb3_IVP target run
	 `make aophysb3`

list of supported platforms [help x86_64 aophysb3]
```

###### target
```
make aophysb3
```

## RESOURCES
- [CSDS Narmada](https://csds-server-vpcnarmada.l3.vsscloud.in/)
- [CSDS beIN](https://csds-tv.bein.com/)
- [CSDS Astro](https://csds-astro.astro.com.my/)
