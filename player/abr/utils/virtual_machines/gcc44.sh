#!/usr/bin/env bash

# ubuntu setup gcc/g++ 4.4

echo "Provisioning GCC 4.4"

# setup default compiler as alternative
update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-4.6 10 --slave /usr/bin/g++ g++ /usr/bin/g++-4.6
# install older compiler
apt-get install -y gcc-4.4 g++-4.4
# prefer older compiler
update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-4.4 20 --slave /usr/bin/g++ g++ /usr/bin/g++-4.4

gcc -v

echo "Provisioning GCC 4.4 Complete"
