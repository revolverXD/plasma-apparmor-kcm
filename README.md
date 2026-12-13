# Plasma AppArmor KCM (`kcm_apparmor`)

A standalone **KDE Plasma 6 System Settings** module (KCM) for monitoring and managing **AppArmor** security profiles, confined processes, and audit denials on both **KDE Plasma Desktop** and **Plasma Mobile**.

## Features
- **Unprivileged status check on open:** Reads `/sys/module/apparmor/parameters/enabled`, `/sys/kernel/security/lsm`, and `apparmor.service` state without prompting for a password.
- **Polkit-elevated management (`auth_admin_keep`):** Uses a dedicated, argument-validated helper (`/usr/libexec/plasma-apparmor-helper`) via `pkexec` so you only authenticate once per session window.
- **Profiles tab:** Searchable, filterable (`All` / `Enforce` / `Complain` / `With Processes`) list of all loaded AppArmor profiles with one-click **Enforce**, **Complain**, **Disable**, and **Reload Profiles** actions.
- **Processes tab:** Shows running processes with defined profiles, PIDs, and confinement state (`enforce`, `complain`, `unconfined`).
- **Denials tab:** Parses recent `apparmor="DENIED"` audit entries from `journalctl -k` (with `dmesg` fallback), highlighting profile, operation, target path, and requested/denied masks.

## Dependencies
- Qt 6 (`Core`, `Quick`)
- KDE Frameworks 6 (`ECM`, `CoreAddons`, `KCMUtils`, `I18n`, `Kirigami`)
- `polkit` (`pkexec`)
- `apparmor` (`aa-status`, `aa-enforce`, `aa-complain`, `aa-disable`, `apparmor_parser`)

## Build & Install

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j"$(nproc)"
sudo cmake --install build
```

Then open **System Settings → Security & Privacy → AppArmor**, or launch directly:

```bash
kcmshell6 kcm_apparmor
```

## License
GNU General Public License v2.0 or later ([LICENSE](LICENSE)).
