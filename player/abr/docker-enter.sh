#!/bin/bash

# Helper script that enters container used for building abre
# Match the current user and group to ensure file permissions are sensible
DOCKER_USER=`id -u`:`id -g`
# Use docker image listed in text file to ensure same version is used here and in Jenkins
DOCKER_IMAGE=$(<docker-image.txt)
# Configure IPv6 support inside container so our tests work
DOCKER_SYSCTL="--sysctl net.ipv6.bindv6only=1 --sysctl net.ipv6.conf.all.disable_ipv6=0 --sysctl net.ipv6.conf.default.disable_ipv6=0"
# Capabilities - enable debugging
DOCKER_CAPS="--cap-add=SYS_PTRACE"

# setup lcov for coverage in same way as CI does
if [ -z ${LCOV+x} ]; then
    export LCOV="lcov --rc lcov_branch_coverage=1"
    export GENHTML="genhtml --branch-coverage --demangle-cpp"
fi

# To match CI we map the directory above the current dir so we can copy libs there
DOCKER_BASE_DIR=`readlink -f -- "${PWD}/../"`

IVY_CACHE=`git config --get ivy.cache`
if [ -z ${IVY_CACHE+x} ]; then
    echo "No ivy cache configured, resolve deps may fail"
    echo "Try running: git config --add ivy.cache ${DOCKER_BASE_DIR}/ivycache/cache"
fi

CMD="/bin/bash"
ARGS="--login"
# Take script arguments and run them in bash inside container instead of just starting bash shell
if [ "$#" -ne 0 ]; then
    CMD="/bin/bash -c"
    ARGS="$@"
fi
# switch to docker container, script ends here
# Docker maps current directory into container at same path, starts commands from that directory, passing some environment variables into container
set -x
exec docker run --user $DOCKER_USER --env-file docker.env --ulimit core=0 --rm -it --volume ${DOCKER_BASE_DIR}:${DOCKER_BASE_DIR} --workdir $PWD $DOCKER_CAPS $DOCKER_SYSCTL --log-driver=none $DOCKER_IMAGE $CMD "$ARGS"

