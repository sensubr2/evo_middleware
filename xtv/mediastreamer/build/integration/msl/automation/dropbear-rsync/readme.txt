This directory contains a customized dropbear executable with two changes:

1. It looks for known_hosts in $DROPBEARHOME/.ssh instead of $HOME. This way, we don't interefere with the SSH installation on the client

2. It's statically linked against uClibc, not glibc. glibc doens't really allow static linking when using functions that rely on NSS (e.g., getaddrinfo, getpwuid), and so we need to have the same glibc available at runtime. This defeats the purpose of static linking, of course.

To recompile, extract buildroot, and run

make defconfig # Default configuration options
make -j5 # Compile
export PATH=`pwd`/output/host/usr/bin

Then extract dropbear, and run

patch -p0 < dropbear-2012.55.diff
./configure --disable-zlib --host=i686-unknown-linux-uclibc
make PROGRAMS=dbclient STATIC=1

I ran this all on a 32 bit host. It will _probably_ work on a 64 bit one as well, since I believe the default in buildroot is for an i386 system. But I didn't try it.

-- Mike Miller (mmiller@nds.com)
23/9/2012
