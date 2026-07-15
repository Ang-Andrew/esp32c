#!/usr/bin/env bash
set -euo pipefail

profile="${1:-test}"
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
profile_defaults="${project_dir}/sdkconfig.defaults.${profile}"
local_defaults="${project_dir}/sdkconfig.defaults.local"

if [[ ! -f "${profile_defaults}" ]]; then
    echo "Unknown environment '${profile}'." >&2
    echo "Expected ${profile_defaults}" >&2
    echo "Valid environments: test, prod" >&2
    exit 2
fi

defaults="sdkconfig.defaults;sdkconfig.defaults.${profile}"
if [[ -f "${local_defaults}" ]]; then
    defaults="${defaults};sdkconfig.defaults.local"
else
    echo "No sdkconfig.defaults.local found; Wi-Fi credentials will remain empty." >&2
    echo "Copy sdkconfig.defaults.local.example to sdkconfig.defaults.local for flashing." >&2
fi

cd "${project_dir}"
if command -v idf.py >/dev/null 2>&1; then
    idf.py -DSDKCONFIG_DEFAULTS="${defaults}" set-target esp32c3 reconfigure
else
    : "${IDF_PATH:?IDF_PATH is not set. Source your ESP-IDF environment first.}"
    : "${IDF_PYTHON_ENV_PATH:?IDF_PYTHON_ENV_PATH is not set. Source your ESP-IDF environment first.}"
    "${IDF_PYTHON_ENV_PATH}/bin/python" "${IDF_PATH}/tools/idf.py" \
        -DSDKCONFIG_DEFAULTS="${defaults}" set-target esp32c3 reconfigure
fi
