#!/bin/bash
set -e
echo "Project root: $PROJECT_SOURCE_DIR"
#PROJECT_SOURCE_DIR  pointing to path
#code/evo_tools/L1tests/#PROJECT_BINARY_DIR pointing to path

echo 'Starting Sphinx doc generation...';
COMPONENT_NAME="$COMPONENT_NAME"
RST_INPUT_DIR="${PROJECT_SOURCE_DIR}/docs"
PROJECT_BINARY_DIR="${PROJECT_SOURCE_DIR}/build"
COMPONENT_DOCS_DIR="${PROJECT_SOURCE_DIR}/tests/${COMPONENT_NAME}/docs"
SPHINX_BUILD_DIR="${PROJECT_SOURCE_DIR}/build/html"


echo "COMPONENT_NAME: $COMPONENT_NAME"
echo "COMPONENT_DOCS_DIR: $COMPONENT_DOCS_DIR"
echo "PROJECT_BINARY_DIR: $PROJECT_BINARY_DIR"
echo "RST_INPUT_DIR: $RST_INPUT_DIR"
echo "SPHINX_BUILD_DIR: $SPHINX_BUILD_DIR"

# setup the virtual environment if it doesn't exist and upgrade pip
    VENV_DIR="${RST_INPUT_DIR}/build/.venv"
    PWD=$(pwd)
    echo "PWD: $PWD"
    cd $RST_INPUT_DIR
    if [ ! -d \"$RST_INPUT_DIR/.env\" ]; then
        python3 -m venv .env || true
        # Create/activate virtualenv
        echo ' Creating virtualenv...'
        source .env/bin/activate
        pip install --upgrade pip setuptools wheel
    fi
    if ! python -c "import sphinx" &> /dev/null; then
        echo "Sphinx not found. Installing..."
        pip install sphinx
        #echo "Error installing Sphinx " >&2 ;
    fi

    conf_file=$RST_INPUT_DIR/conf.py
    # Check if conf.py is present, if not run sphinx-quickstart
    if [ ! -f "$conf_file" ]; then
        sphinx-quickstart
    fi

    #Copy .rst files from COMPONENT_DOCS_DIR to

    for rst in "$COMPONENT_DOCS_DIR"/*.rst; do
        fname=$(basename "$rst")
        if [ "$fname" != "index.rst" ]; then
            cp -u "$rst" "$RST_INPUT_DIR/"
        fi
    done
# Create SPHINX_BUILD_DIR if it doesn't exist
    mkdir -p "$SPHINX_BUILD_DIR"

# Copy .html files from tests and its subdirectories docs folder if already present to SPHINX_BUILD_DIR for view all the html files.
    find "$PROJECT_SOURCE_DIR/tests" "$PROJECT_SOURCE_DIR/tests"/*/docs -name "*.html" -print0 | while IFS= read -r -d $'\0' test_html; do
        cp -u "$test_html" "$SPHINX_BUILD_DIR/"
    done
    echo 'Running sphinx-build...'
    $RST_INPUT_DIR/.env/bin/sphinx-build -b html $RST_INPUT_DIR/ $SPHINX_BUILD_DIR

    echo "Docs built in $SPHINX_BUILD_DIR"
    deactivate
    cd $PWD
