#!/bin/bash

# Helper script that runs make inside a docker container
exec ./docker-enter.sh "Resolve_Deps/scripts/resolve_deps.sh && make $@"
