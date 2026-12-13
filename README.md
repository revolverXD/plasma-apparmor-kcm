<div align="center">

# Plasma AppArmor KCM (`kcm_apparmor`)

**A KDE Plasma 6 System Settings module for monitoring and managing AppArmor**  
Works on KDE Plasma 6 Desktop & Plasma Mobile · x86_64 & ARM64

![Plasma](https://img.shields.io/badge/KDE%20Plasma-6-1d99f3?style=flat-square&logo=kde&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-6-41cd52?style=flat-square&logo=qt&logoColor=white)
![AppArmor](https://img.shields.io/badge/LSM-AppArmor-ff6f00?style=flat-square&logo=linux&logoColor=white)
![License](https://img.shields.io/badge/License-GPL--2.0-lightgrey?style=flat-square)

</div>

---

## Screenshot

![AppArmor KCM shown in KDE Plasma Mobile on Lenovo Legion Y700 Gen 5](screenshots/Screenshot_20261213_172425.png)

*`kcm_apparmor` running inside System Settings → Security & Privacy on KDE Plasma Mobile 6.8 (Lenovo Legion Y700 Gen 5, Linux 7.4-rc6).*

---

## Features

- **Unprivileged live status on open:** Reads `/sys/module/apparmor/parameters/enabled`, `/sys/kernel/security/lsm`, and `apparmor.service` state without prompting for a password.
- **Polkit-elevated management (`auth_admin_keep`):** Uses a dedicated, argument-validated helper (`plasma-apparmor-helper`) via `pkexec` so you authenticate once per session window instead of on every click.
- **Profiles tab:** Searchable, filterable (`All` / `Enforce` / `Complain` / `With Processes`) list of all loaded AppArmor profiles with one-click **Enforce**, **Complain**, **Disable**, and **Reload Profiles** actions.
- **Processes tab:** Displays running processes that have a defined profile, their PIDs, and live confinement state (`enforce`, `complain`, or `unconfined`).
- **Audit Logs tab:** Displays AppArmor kernel audit events (`DENIED`, `ALLOWED`, `STATUS`) from `journalctl -k` (with `dmesg` fallback), with event-type filter, text search, color-coded badges, and an optional raw monospace audit line view.
- **Responsive Kirigami UI:** Designed for both desktop System Settings and touchscreen Plasma Mobile form factors.

---

## Requirements (Any Linux System)

### 1. Kernel Requirements
Your running Linux kernel must have AppArmor enabled:
- `CONFIG_SECURITY_APPARMOR=y`
- `apparmor` included in `CONFIG_LSM` (or enabled via kernel command line, e.g. `lsm=landlock,lockdown,yama,integrity,apparmor,bpf apparmor=1`)
- `securityfs` mounted at `/sys/kernel/security` (standard on systemd distributions)

Quick check:
```bash
cat /sys/module/apparmor/parameters/enabled   # should print Y
cat /sys/kernel/security/lsm                  # should include apparmor
```

### 2. Runtime Requirements
- **KDE Plasma 6** (`systemsettings`, `kcmutils`, `kirigami`)
- **Polkit** (`pkexec` + an active Polkit authentication agent such as `polkit-kde-agent-1`)
- **AppArmor userspace tools** (`aa-status` with `--json` support, `aa-enforce`, `aa-complain`, `aa-disable`, `apparmor_parser`)
- **systemd** (`systemctl` and `journalctl` for `apparmor.service` and audit logs; falls back to `dmesg` and `apparmor_parser` if `journalctl` or `apparmor.service` is unavailable)

### 3. Build Dependencies

| Distribution | Install Build & Runtime Dependencies |
|---|---|
| **Arch Linux / Arch ARM** | `sudo pacman -S cmake extra-cmake-modules gcc qt6-base qt6-declarative kcoreaddons kcmutils ki18n kirigami apparmor polkit` |
| **Debian / Ubuntu** | `sudo apt install cmake extra-cmake-modules g++ qt6-base-dev qt6-declarative-dev libkf6coreaddons-dev libkf6kcmutils-dev libkf6i18n-dev qml6-module-org-kde-kirigami apparmor apparmor-utils policykit-1` |
| **Fedora** | `sudo dnf install cmake extra-cmake-modules gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel kf6-kcoreaddons-devel kf6-kcmutils-devel kf6-ki18n-devel kf6-kirigami apparmor apparmor-utils polkit` |
| **openSUSE** | `sudo zypper install cmake extra-cmake-modules gcc-c++ qt6-base-devel qt6-declarative-devel kf6-kcoreaddons-devel kf6-kcmutils-devel kf6-ki18n-devel kf6-kirigami-imports apparmor-parser apparmor-utils polkit` |

---

## Build & Install

### Arch Linux / Arch ARM (`libexec` is `/usr/lib`)
```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr -DKDE_INSTALL_LIBEXECDIR=lib
cmake --build build -j"$(nproc)"
sudo cmake --install build
```

### Debian / Ubuntu / Fedora / openSUSE (default `libexec` is `/usr/libexec`)
```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j"$(nproc)"
sudo cmake --install build
```

### Verify Installation
```bash
kcmshell6 --list | grep -i apparmor
pkaction --action-id org.kde.kcm.apparmor.manage --verbose
```

Open **System Settings → Security & Privacy → AppArmor**, or launch directly:
```bash
kcmshell6 kcm_apparmor
```

---

## Security Design

- No arbitrary shell commands are passed to `pkexec`.
- Polkit policy (`org.kde.kcm.apparmor.manage`) is bound strictly to the installed `plasma-apparmor-helper` path via `org.freedesktop.policykit.exec.path`.
- `plasma-apparmor-helper` validates every subcommand against a fixed allowlist (`status`, `denials`, `logs`, `enforce`, `complain`, `disable`, `reload`, `service-enable`, `service-disable`) and rejects profile names containing `..`, `//`, leading `-`, or shell metacharacters.

---

## License

This project is licensed under the **GNU General Public License v2.0** ([LICENSE](LICENSE)).
