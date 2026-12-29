# HL Installer

Build with `eazybuild -f build.c` and run from the project directory. The
installer expects its `assets` directory next to the executable's working
directory, as in HLD's `/usr/bin/hlinstaller` launcher.

The installer requires a root session booted from the HLD live image in UEFI
mode. The review screen starts a destructive installation: the entire selected
drive is erased, a 512 MiB EFI partition and an ext4 root partition are created,
and the live HLD system and Limine are copied to it. Mounted devices, devices
with holders, and media labelled `HLD_LIVE` are excluded. The first two eligible
whole drives are shown. The user account needs a password; root is locked.

Current limitations: manual partitioning, network setup, and applying the
language, time zone and keyboard selections are not implemented. Those setup
screens are previews. The installer does not configure firmware boot entries;
the UEFI fallback loader is installed. It does not support BIOS installation.

HLD's `recipes/hlinstaller.sh` builds a fixed Git revision. To include these
changes in an HLD image, commit and publish the installer changes, update that
recipe to the new revision, run the recipe and rebuild the ISO. The existing ISO
and HLD root filesystem are not changed by building this repository.

A non-destructive backend check can be run as an unprivileged user:

```sh
cc -std=c11 -Wall -Wextra -Werror tests/backend_test.c src/backend.c -o /tmp/hlinstaller-backend-test
/tmp/hlinstaller-backend-test
```
