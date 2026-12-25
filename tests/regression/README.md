# Regression tests per distribution

Run from the repository root:

```sh
bash tests/regression/run.sh DISTRO [SUITE...]
```

`DISTRO` is one of `ubuntu.2204`, `ubuntu.2404`, `ubuntu.2604`,
`debian.bookworm`, `debian.trixie`, `fedora.latest`, `opensuse` and `arch`.
Podman must be available. An ordinary user can run it, so no root and no daemon
are needed. If its container network cannot reach package mirrors, set
`BUILD_NETWORK=host`. This changes build networking only.

Each run starts from the build image in `.docker`, builds the distribution's own
package (deb, rpm or pacman), installs it, and runs the suites as an ordinary
user in a container without network, capabilities, host mounts or devices. Logs go
to a new `build/regression-<distribution>-*` directory.

| Suite | Checks |
| --- | --- |
| `package` | files, linkage, removal of an installed nimf, no system unit, user unit disabled, IBus component, schemas, Mozc enabled with its helper, Qt5 and Qt6 plugin directories, no dependency on Qt5 |
| `migration` | moving from Fcitx5, IBus and Nimf: removal of the old packages, copied settings, old settings in the home directory, the variables of a new Wayland or X11 login, and typing with the old Korean layout |
| `unit` | `make check` with the distribution's libraries, `update-version.sh` |
| `daemon` | start without a display, XIM registration in plain X11, clean exit |
| `ibus` | the IBus engine without a daemon, with a daemon that starts late, and after a restart: start time, composition, password fields, tray icon |
| `toolkits` | typing Hangul into GTK3, GTK4, Qt5 and Qt6 programs on Wayland and X11, and through XIM. Password fields, except through XIM, and password prompts in VTE terminals. Then `Ctrl+Alt+J` and Japanese with the Mozc of the distribution |
| `kwin` | composition, key repeat, clicks, focus changes and password fields in KWin with input-method-v1, and with a daemon that KWin did not start |
| `sway` | the same in sway with input-method-v2 |

The `migration` suite runs the commands of [INSTALL.md](../../INSTALL.md), so it
fails when a command there is wrong. The suites have no root and no network. For
this reason `migrate.sh` runs the steps that need the old packages while the image
builds, and the suite checks the result. Its log is in `migration/migrate.log`.

A suite that cannot run counts as a failure. The exception is `sway` on openSUSE
Leap, which may lack the package.

The compositors are the distribution's own, run headless with software
rendering. `nimfx-inject` types through virtual-keyboard-v1 in sway and through
the fake-input protocol in KWin. The entry probes log the text, preedit, keys and
focus that a real program sees. In the `ibus` suite, `nimfx-ibus-probe` selects the
engine and types through `ibus-daemon`, as GNOME Shell does.

## Adding a case

Cases for both compositors go to `suites/wayland-cases.sh`. To see whether a case
catches a bug, run it on a package without the fix.

## Limits

- Arch has the Mozc helper only in the AUR, so the Arch run does not type Japanese.
  `tests/mozc` covers Arch with a Mozc built from source.
- The `migration` suite does not log in. It reads the files that a login reads, in
  the same order. It does not run the GNOME and Cinnamon commands of the guide, and
  it does not try the lines for sway, labwc, Hyprland and Wayfire.
- Tray menus, GNOME Shell itself, fractional scaling and ARM64 are not covered.
- KWin after 6.8 no longer has a renderer that works without a graphics device or
  `/dev/udmabuf`, so the containers will need one of them then.
