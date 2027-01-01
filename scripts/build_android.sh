#!/usr/bin/env bash
set -euo pipefail

UE_ROOT="${UE_ROOT:-/www/Ue5/Engine}"
ANDROID_HOME="${ANDROID_HOME:-/www/Ue5/AndroidSDK}"
NDK_VER="27.2.12479018"
ANDROID_NDK_ROOT="${ANDROID_HOME}/ndk/${NDK_VER}"
JAVA_HOME="${JAVA_HOME:-/usr/lib/jvm/java-17-openjdk-amd64}"
KEYSTORE_PATH="${KEYSTORE_PATH:-/www/Ue5/keystore/dropzone.keystore}"
OUT_DIR="${OUT_DIR:-/www/Ue5/builds}"

export UE_ROOT ANDROID_HOME ANDROID_SDK_ROOT="${ANDROID_HOME}" ANDROID_NDK_ROOT NDKROOT="${ANDROID_NDK_ROOT}" JAVA_HOME

# Ensure NDK r27c + Android 35 (required by UE 5.9) are installed
SDKM="${ANDROID_HOME}/cmdline-tools/latest/bin/sdkmanager"
if [ ! -d "${ANDROID_NDK_ROOT}" ] && [ -x "${SDKM}" ]; then
  echo "=== Installing Android NDK r27c (${NDK_VER}) + Android 35 for UE 5.9 ==="
  yes | "${SDKM}" --licenses >/dev/null || true
  "${SDKM}" "platforms;android-35" "build-tools;35.0.0" "ndk;${NDK_VER}"
fi

PROJ_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UPROJ="${PROJ_DIR}/DropZoneUE5.uproject"
RUNUAT="${UE_ROOT}/Engine/Build/BatchFiles/RunUAT.sh"

if [ ! -x "${RUNUAT}" ]; then
  echo "ERROR: Unreal Engine RunUAT.sh not found at ${RUNUAT}"
  exit 1
fi

# Detect UE5 minor version (e.g. 5.5, 5.6, 5.7, 5.8) and sync matching ALS-Refactored tag
BUILD_VER_FILE="${UE_ROOT}/Engine/Build/Build.version"
UE_MAJOR=5
UE_MINOR=5
if [ -f "${BUILD_VER_FILE}" ]; then
  UE_MAJOR=$(jq -r '.MajorVersion // 5' "${BUILD_VER_FILE}")
  UE_MINOR=$(jq -r '.MinorVersion // 5' "${BUILD_VER_FILE}")
fi
UE_ASSOC="${UE_MAJOR}.${UE_MINOR}"
echo "Detected UE ${UE_ASSOC} at ${UE_ROOT}"

# Keep .uproject EngineAssociation aligned with installed UE
jq --arg v "${UE_ASSOC}" '.EngineAssociation = $v' "${UPROJ}" > "${UPROJ}.tmp" && mv "${UPROJ}.tmp" "${UPROJ}"

# Clone or update Sixze/ALS-Refactored matching installed UE version
ALS_DIR="${PROJ_DIR}/Plugins/ALS-Refactored"
ALS_TAG="ue-${UE_ASSOC}"
if [ "${UE_MINOR}" -ge 8 ]; then
  ALS_TAG="main"
fi

if [ ! -d "${ALS_DIR}/.git" ]; then
  mkdir -p "${PROJ_DIR}/Plugins"
  git clone --depth 1 --branch "${ALS_TAG}" https://github.com/Sixze/ALS-Refactored.git "${ALS_DIR}" \
    || git clone --depth 1 https://github.com/Sixze/ALS-Refactored.git "${ALS_DIR}"
else
  git -C "${ALS_DIR}" fetch --depth 1 origin "${ALS_TAG}" || true
  git -C "${ALS_DIR}" checkout "${ALS_TAG}" || true
fi

# Align ALS.uplugin EngineVersion with installed UE (prevents UE 5.9 skipping plugin load!)
if [ -f "${ALS_DIR}/ALS.uplugin" ]; then
  jq --arg v "${UE_ASSOC}.0" '.EngineVersion = $v' "${ALS_DIR}/ALS.uplugin" > "${ALS_DIR}/ALS.uplugin.tmp" && mv "${ALS_DIR}/ALS.uplugin.tmp" "${ALS_DIR}/ALS.uplugin"
  echo "Aligned ALS.uplugin EngineVersion -> ${UE_ASSOC}.0"
fi

# UE 5.9 compatibility patch for ALS-Refactored ControlRig chain length node
CHAIN_CPP="${ALS_DIR}/Source/ALS/Private/Nodes/AlsRigUnit_ChainLength.cpp"
if [ "${UE_MINOR}" -ge 9 ] && [ -f "${CHAIN_CPP}" ]; then
  python3 - "${CHAIN_CPP}" <<'PYEOF'
import sys
p = sys.argv[1]
s = open(p).read()
old = """\t\tconst auto* SingleParentElement{Cast<FRigSingleParentElement>(DescendantElement)};
\t\tif (SingleParentElement != nullptr)
\t\t{
\t\t\tParentElement = SingleParentElement->ParentElement;
\t\t\tChainLength = CalculateChainLength(AncestorElement, ParentElement, Hierarchy, TransformType, VisitedElements);
\t\t}
\t\telse
\t\t{
\t\t\tconst auto* MultiParentElement{Cast<FRigMultiParentElement>(DescendantElement)};
\t\t\tif (MultiParentElement != nullptr)
\t\t\t{
\t\t\t\tfor (const auto& ParentConstraint : MultiParentElement->ParentConstraints)
\t\t\t\t{
\t\t\t\t\tParentElement = ParentConstraint.ParentElement;
\t\t\t\t\tChainLength = CalculateChainLength(AncestorElement, ParentElement, Hierarchy, TransformType, VisitedElements);

\t\t\t\t\tif (ChainLength >= 0.0f)
\t\t\t\t\t{
\t\t\t\t\t\tbreak;
\t\t\t\t\t}
\t\t\t\t}
\t\t\t}
\t\t}"""
new = """\t\tfor (const FRigElementKey& ParentKey : Hierarchy->GetParents(DescendantElement->GetKey()))
\t\t{
\t\t\tParentElement = const_cast<FRigTransformElement*>(Cast<FRigTransformElement>(Hierarchy->Find(ParentKey)));
\t\t\tChainLength = CalculateChainLength(AncestorElement, ParentElement, Hierarchy, TransformType, VisitedElements);
\t\t\tif (ChainLength >= 0.0f)
\t\t\t{
\t\t\t\tbreak;
\t\t\t}
\t\t}"""
if old in s:
    open(p, "w").write(s.replace(old, new))
    print("Patched AlsRigUnit_ChainLength.cpp for UE 5.9")
PYEOF
fi

# Copy Android signing keystore
mkdir -p "${PROJ_DIR}/Build/Android"
if [ -f "${KEYSTORE_PATH}" ]; then
  cp -f "${KEYSTORE_PATH}" "${PROJ_DIR}/Build/Android/dropzone.keystore"
fi

mkdir -p "${OUT_DIR}"

echo "=== Downloading & Caching Real CC0 Assets ==="
chmod +x "${PROJ_DIR}/scripts/download_assets.sh"
ASSETS_CACHE="/www/Ue5/assets_cache" "${PROJ_DIR}/scripts/download_assets.sh"

echo "=== Building DropZoneUE5Editor & Importing Assets into /Game/DropZoneAssets ==="
BUILD_SH="${UE_ROOT}/Engine/Build/BatchFiles/Linux/Build.sh"
EDITOR_CMD="${UE_ROOT}/Engine/Binaries/Linux/UnrealEditor-Cmd"
IMPORT_PY="${PROJ_DIR}/scripts/import_assets.py"

if [ "$(id -u)" -eq 0 ]; then
  id -u ue5builder >/dev/null 2>&1 || useradd -m -s /bin/bash ue5builder
  if [ ! -f /www/Ue5/.ue5builder_ready ]; then
    chown -R ue5builder:ue5builder /www/Ue5/Engine /www/Ue5/AndroidSDK /www/Ue5/keystore /www/Ue5/builds
    touch /www/Ue5/.ue5builder_ready
  fi
  chown -R ue5builder:ue5builder "${PROJ_DIR}" "${OUT_DIR}" /www/Ue5/assets_cache
  su -s /bin/bash ue5builder -c "export UE_ROOT='${UE_ROOT}' HOME=/home/ue5builder ASSETS_CACHE=/www/Ue5/assets_cache; '${BUILD_SH}' DropZoneUE5Editor Linux Development -Project='${UPROJ}' -WaitMutex && '${EDITOR_CMD}' '${UPROJ}' -NullRHI -unattended -nop4 -nosplash -ExecutePythonScript='${IMPORT_PY}'"
else
  "${BUILD_SH}" DropZoneUE5Editor Linux Development -Project="${UPROJ}" -WaitMutex
  "${EDITOR_CMD}" "${UPROJ}" -NullRHI -unattended -nop4 -nosplash -ExecutePythonScript="${IMPORT_PY}"
fi

echo "=== Building & Cooking DropZoneUE5 for Android (ARM64 Vulkan, Headless) ==="
if [ "$(id -u)" -eq 0 ]; then
  su -s /bin/bash ue5builder -c "export UE_ROOT='${UE_ROOT}' ANDROID_HOME='${ANDROID_HOME}' ANDROID_SDK_ROOT='${ANDROID_SDK_ROOT}' ANDROID_NDK_ROOT='${ANDROID_NDK_ROOT}' NDKROOT='${NDKROOT}' JAVA_HOME='${JAVA_HOME}' HOME=/home/ue5builder; '${RUNUAT}' BuildCookRun -project='${UPROJ}' -noP4 -platform=Android -cookflavor=ASTC -clientconfig=Development -targetplatform=Android -architecture=arm64 -build -cook -stage -pak -package -archive -archivedirectory='${OUT_DIR}' -nullrhi -unattended -utf8output"
else
  "${RUNUAT}" BuildCookRun \
    -project="${UPROJ}" \
    -noP4 \
    -platform=Android \
    -cookflavor=ASTC \
    -clientconfig=Development \
    -targetplatform=Android \
    -architecture=arm64 \
    -build \
    -cook \
    -stage \
    -pak \
    -package \
    -archive \
    -archivedirectory="${OUT_DIR}" \
    -nullrhi \
    -unattended \
    -utf8output
fi

echo "=== Build complete! APKs in ${OUT_DIR}: ==="
find "${OUT_DIR}" -name "*.apk" -exec ls -lh {} +
