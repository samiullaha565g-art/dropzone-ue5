# Drop Zone UE5 (Android Vulkan + ALS-Refactored)

Unreal Engine 5 C++ battle royale starter with **ALS-Refactored** (`Sixze/ALS-Refactored`, MIT) and a headless **Ubuntu 22.04 VPS** Android build pipeline under `/www/Ue5`.

## VPS Setup (Ubuntu 22.04, `/www/Ue5`)

1. Run the setup script on your VPS:
```bash
git clone https://github.com/samiullaha565g-art/dropzone-ue5.git /www/Ue5/dropzone-ue5
cd /www/Ue5/dropzone-ue5
chmod +x scripts/setup_vps.sh scripts/build_android.sh
./scripts/setup_vps.sh
```

2. Extract Epic's precompiled **Linux Unreal Engine 5** archive (from [unrealengine.com/en-US/linux](https://www.unrealengine.com/en-US/linux)) into `/www/Ue5/Engine`:
```bash
unzip Linux_Unreal_Engine_5.*.zip -d /www/Ue5/Engine
ls /www/Ue5/Engine/Engine/Build/BatchFiles/RunUAT.sh
```

3. Register the **GitHub Actions Self-Hosted Runner** (Repo → Settings → Actions → Runners → New self-hosted runner):
```bash
cd /www/Ue5/actions-runner
./config.sh --url https://github.com/samiullaha565g-art/dropzone-ue5 --token <YOUR_RUNNER_TOKEN>
sudo ./svc.sh install && sudo ./svc.sh start
```

Every push to `main` (or manual **Run workflow** in GitHub Actions) will automatically compile C++, sync `ALS-Refactored`, cook & package the ARM64 Vulkan `.apk` headlessly (`-nullrhi`), and upload it to **GitHub Releases**.

## Manual Local Build on VPS
```bash
cd /www/Ue5/dropzone-ue5
./scripts/build_android.sh
# Output APK -> /www/Ue5/builds/
```
