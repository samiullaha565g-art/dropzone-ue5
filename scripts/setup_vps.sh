#!/usr/bin/env bash
set -euo pipefail

# Drop Zone UE5 — Ubuntu 22.04 VPS Setup under /www/Ue5
# Target hardware: Ryzen 5 3600 (6C/12T) + 64 GB RAM (CPU-only headless Android builder)

UE_BASE="/www/Ue5"
UE_ENGINE="${UE_BASE}/Engine"
ANDROID_SDK="${UE_BASE}/AndroidSDK"
KEYSTORE_DIR="${UE_BASE}/keystore"
RUNNER_DIR="${UE_BASE}/actions-runner"
BUILDS_DIR="${UE_BASE}/builds"

echo "=== [1/5] Installing Ubuntu 22.04 build dependencies ==="
sudo apt-get update
sudo apt-get install -y \
  openjdk-17-jdk clang lld cmake ninja-build git git-lfs \
  unzip curl jq ca-certificates libvulkan1 libglu1-mesa \
  libxrandr2 libxinerama1 libxcursor1 libxi6

# Install GitHub CLI (gh) if missing
if ! command -v gh >/dev/null 2>&1; then
  curl -fsSL https://cli.github.com/packages/githubcli-archive-keyring.gpg | sudo dd of=/usr/share/keyrings/githubcli-archive-keyring.gpg
  sudo chmod go+r /usr/share/keyrings/githubcli-archive-keyring.gpg
  echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/githubcli-archive-keyring.gpg] https://cli.github.com/packages stable main" | sudo tee /etc/apt/sources.list.d/github-cli.list >/dev/null
  sudo apt-get update && sudo apt-get install -y gh
fi

echo "=== [2/5] Preparing /www/Ue5 directory tree ==="
sudo mkdir -p "${UE_ENGINE}" "${ANDROID_SDK}" "${KEYSTORE_DIR}" "${RUNNER_DIR}" "${BUILDS_DIR}"
sudo chown -R "$(whoami):$(id -gn)" "${UE_BASE}"

echo "=== [3/5] Installing Android SDK 34 + NDK r25b into ${ANDROID_SDK} ==="
CMDLINE_DIR="${ANDROID_SDK}/cmdline-tools/latest"
if [ ! -x "${CMDLINE_DIR}/bin/sdkmanager" ]; then
  mkdir -p "${ANDROID_SDK}/cmdline-tools"
  curl -fsSL "https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip" -o /tmp/cmdline-tools.zip
  unzip -q /tmp/cmdline-tools.zip -d /tmp/cmdline-extract
  mv /tmp/cmdline-extract/cmdline-tools "${CMDLINE_DIR}"
  rm -rf /tmp/cmdline-tools.zip /tmp/cmdline-extract
fi

export JAVA_HOME="/usr/lib/jvm/java-17-openjdk-amd64"
export ANDROID_HOME="${ANDROID_SDK}"
export ANDROID_SDK_ROOT="${ANDROID_SDK}"
yes | "${CMDLINE_DIR}/bin/sdkmanager" --licenses >/dev/null || true
"${CMDLINE_DIR}/bin/sdkmanager" \
  "platform-tools" \
  "platforms;android-34" \
  "platforms;android-35" \
  "build-tools;34.0.0" \
  "build-tools;35.0.0" \
  "ndk;27.2.12479018"

echo "=== [4/5] Generating Android signing keystore ==="
if [ ! -f "${KEYSTORE_DIR}/dropzone.keystore" ]; then
  keytool -genkeypair -v \
    -keystore "${KEYSTORE_DIR}/dropzone.keystore" \
    -alias dropzonekey -keyalg RSA -keysize 2048 -validity 10000 \
    -storepass android -keypass android \
    -dname "CN=DropZone, OU=Mobile, O=DropZone, L=Unknown, S=Unknown, C=US"
fi

sudo tee /etc/profile.d/ue5_android.sh >/dev/null <<EOF
export UE_ROOT="${UE_ENGINE}"
export ANDROID_HOME="${ANDROID_SDK}"
export ANDROID_SDK_ROOT="${ANDROID_SDK}"
export ANDROID_NDK_ROOT="${ANDROID_SDK}/ndk/27.2.12479018"
export NDKROOT="${ANDROID_SDK}/ndk/27.2.12479018"
export JAVA_HOME="/usr/lib/jvm/java-17-openjdk-amd64"
export PATH="\$JAVA_HOME/bin:\$ANDROID_HOME/platform-tools:\$PATH"
EOF

echo "=== [5/5] Downloading GitHub Actions Self-Hosted Runner into ${RUNNER_DIR} ==="
if [ ! -f "${RUNNER_DIR}/config.sh" ]; then
  RUNNER_VER=$(curl -fsSL https://api.github.com/repos/actions/runner/releases/latest | jq -r '.tag_name' | sed 's/^v//')
  curl -fsSL "https://github.com/actions/runner/releases/download/v${RUNNER_VER}/actions-runner-linux-x64-${RUNNER_VER}.tar.gz" -o /tmp/gh-runner.tar.gz
  tar -xzf /tmp/gh-runner.tar.gz -C "${RUNNER_DIR}"
  rm -f /tmp/gh-runner.tar.gz
fi

echo ""
echo "================================================================="
echo " /www/Ue5 base setup complete!"
echo "================================================================="
echo "Next 2 manual steps (1-time):"
echo "  1) Place Epic's precompiled Linux UE5 archive into ${UE_ENGINE}"
echo "     (from https://www.unrealengine.com/en-US/linux):"
echo "       unzip Linux_Unreal_Engine_5.*.zip -d ${UE_ENGINE}"
echo "     Verify: ls ${UE_ENGINE}/Engine/Build/BatchFiles/RunUAT.sh"
echo ""
echo "  2) Register GitHub Self-Hosted Runner:"
echo "       cd ${RUNNER_DIR}"
echo "       ./config.sh --url https://github.com/samiullaha565g-art/dropzone-ue5 --token <YOUR_RUNNER_TOKEN>"
echo "       sudo ./svc.sh install && sudo ./svc.sh start"
echo "================================================================="
