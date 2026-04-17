#!/bin/bash
# Feature Delivery PR Report Generator
# Wrapper script to run the feature delivery PR analyzer

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

# Check if GITHUB_TOKEN is set
if [ -z "$GITHUB_TOKEN" ]; then
    echo "Error: GITHUB_TOKEN environment variable is not set"
    echo ""
    echo "Please set your GitHub token:"
    echo "  export GITHUB_TOKEN='your_github_token_here'"
    echo ""
    echo "You can create a token at: https://github.com/settings/tokens"
    echo "Required permissions: repo (read)"
    exit 1
fi

# Set default repository if not set
if [ -z "$GITHUB_REPOSITORY" ]; then
    export GITHUB_REPOSITORY="synamedia-evo-sw/evo_middleware"
    echo "Using default repository: $GITHUB_REPOSITORY"
fi

# Check if Python dependencies are installed
python3 -c "import requests, pytz" 2>/dev/null
if [ $? -ne 0 ]; then
    echo "Installing required Python packages..."
    pip install requests pytz
fi

# Run the analyzer
cd "$REPO_ROOT"
python3 "$SCRIPT_DIR/get_feature_delivery_prs.py" "$@"
