#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
SML_ROOT="/mnt/Workspace/Antigravity/SatisfactorySpaceElevatorMOD/tools/SatisfactoryModLoader"
UPROJECT="${SML_ROOT}/FactoryGame.uproject"
RUN_UAT="/mnt/Workspace/UnrealEngineCSS/Engine/Build/BatchFiles/RunUAT.sh"
BUILD_LINUX_SH="/mnt/Workspace/UnrealEngineCSS/Engine/Build/BatchFiles/Linux/Build.sh"
DIST_DIR="${REPO_ROOT}/dist"
ARCHIVE_SRC="${SML_ROOT}/Saved/ArchivedPlugins/PEPScienceHardDrives"

echo "=== [1/6] Running C++20 standalone node compaction & math unit tests ==="
mkdir -p "${REPO_ROOT}/build"
g++ -std=c++20 -Wall -Wextra -Werror \
  -I "${REPO_ROOT}/PEPScienceHardDrives/Source/PEPScienceHardDrives/Public" \
  "${REPO_ROOT}/PEPScienceHardDrives/Tests/test_node_compaction.cpp" \
  -o "${REPO_ROOT}/build/test_node_compaction"
"${REPO_ROOT}/build/test_node_compaction"

echo "=== [2/6] Validating .uplugin, DataForge YAML refs, and LOCAL_ONLY compat archive ==="
python3 "${SCRIPT_DIR}/build_and_verify.py" --validate-only

echo "=== [3/6] Building FactoryEditor Linux Development module for UAT Cook ==="
"${BUILD_LINUX_SH}" \
  FactoryEditor Linux Development \
  -Project="${UPROJECT}" \
  -Module=PEPScienceHardDrives \
  -WaitMutex

echo "=== [4/6] Packaging PEPScienceHardDrives for Windows, WindowsServer, LinuxServer ==="
UE_WINE_MSVC="${UE_WINE_MSVC:-/home/drakkhis/.local/share/msvc-wine}" \
WINE_MSVC_SHORT_PREFIX="${SML_ROOT}" \
WINE_MSVC_SHORT_DRIVE="s" \
"${RUN_UAT}" \
  -ScriptsForProject="${UPROJECT}" \
  PackagePlugin \
  -project="${UPROJECT}" \
  -clientconfig=Shipping \
  -serverconfig=Shipping \
  -utf8output \
  -DLCName=PEPScienceHardDrives \
  -build \
  -platform=Win64 \
  -server \
  -serverplatform=Win64+Linux \
  -nocompileeditor \
  -installed \
  -merge \
  -ubtargs="-Module=PEPScienceHardDrives"

echo "=== [5/6] Staging release archives to ${DIST_DIR} ==="
mkdir -p "${DIST_DIR}"
rm -f "${DIST_DIR}/PEPScienceHardDrives-1.0.0.smod" "${DIST_DIR}/PEPScienceHardDrives-1.0.0-ficsit-multi-target.smod"
cp -v "${ARCHIVE_SRC}/PEPScienceHardDrives-Windows.zip" "${DIST_DIR}/PEPScienceHardDrives-1.0.0.smod"
cp -v "${ARCHIVE_SRC}/PEPScienceHardDrives.zip" "${DIST_DIR}/PEPScienceHardDrives-1.0.0-ficsit-multi-target.smod"

echo "=== [6/6] Verifying staged release archives in ${DIST_DIR} ==="
python3 "${SCRIPT_DIR}/build_and_verify.py" --verify-dist
echo "Done. Release archives verified in ${DIST_DIR}."
