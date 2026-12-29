#!/usr/bin/env bash
set -euo pipefail
export PATH=/usr/bin:/usr/sbin:/bin:/sbin

eligible() {
  local disk="$1" line mounts names
  mounts=$(lsblk -nrpo MOUNTPOINTS "$disk") || return 1
  names=$(lsblk -nrpo NAME "$disk") || return 1
  [[ "$disk" =~ ^/dev/[a-zA-Z0-9._-]+$ && -b "$disk" ]] || return 1
  [ "$(lsblk -dnro TYPE "$disk")" = disk ] || return 1
  # Mounted descendants, swap, and device-mapper holders must never be overwritten.
  while IFS= read -r line; do [ -z "$line" ] || return 1; done <<< "$mounts"
  while IFS= read -r line; do
    [ -z "$line" ] && continue
    [ -d "/sys/class/block/${line##*/}/holders" ] || return 1
    [ -z "$(ls -A "/sys/class/block/${line##*/}/holders")" ] || return 1
    # The live media mount may be hidden after switch_root.
    [ "$(blkid -p -s LABEL -o value "$line" 2>/dev/null || true)" != HLD_LIVE ] || return 1
  done <<< "$names"
}
if [ "${1:-}" = --list ]; then
  while read -r disk; do
    if eligible "$disk"; then lsblk -dnro PATH,SIZE,MODEL "$disk"; fi
  done < <(lsblk -dnro PATH,TYPE | awk '$2 == "disk" {print $1}')
  exit 0
fi
[ "$(id -u)" -eq 0 ] || { echo 'Run the installer as root.'; exit 1; }
grep -qw 'hld.live=1' /proc/cmdline || { echo 'Installation is only supported from HLD live media.'; exit 1; }
[ -d /sys/firmware/efi ] || { echo 'Boot HLD live in UEFI mode.'; exit 1; }
DISK="${1:-}"
USERNAME="${2:-}"
HOSTNAME_VAL=hld
[[ "$USERNAME" =~ ^[a-z][a-z0-9_-]{0,30}$ ]] || { echo 'Invalid username.'; exit 1; }
read -r USER_PW || { echo 'Could not read password.'; exit 1; }
[ -n "$USER_PW" ] || { echo 'A password is required.'; exit 1; }
ROOT_PW=
eligible "$DISK" || { echo 'Drive is unavailable or in use.'; exit 1; }
[ -z "$(ls -A /mnt 2>/dev/null)" ] || { echo '/mnt must be empty.'; exit 1; }
awk '$5 == "/mnt" { found=1 } END { exit !found }' /proc/self/mountinfo && { echo '/mnt is already mounted.'; exit 1; }
grep -q "^${USERNAME}:" /etc/passwd && { echo 'Username already exists in the live system.'; exit 1; }
for cmd in wipefs sfdisk mkfs.fat mkfs.ext4 bsdtar blkid chpasswd useradd; do
  command -v "$cmd" >/dev/null || { echo "Missing required tool: $cmd"; exit 1; }
done
[ -f /usr/share/limine/BOOTX64.EFI ] && [ -f /boot/vmlinuz ] && [ -f /boot/initramfs.img ] || { echo 'HLD boot files are missing.'; exit 1; }
echo 'PROGRESS 2'
trap 'umount -R /mnt 2>/dev/null || true' EXIT
wipefs -a "$DISK"

# GPT: 512MiB EFI System Partition + rest Linux root
sfdisk --wipe always "$DISK" <<'EOF'
label: gpt
size=512M, type=U
type=L
EOF

udevadm settle --timeout=5 || sleep 1

case "$DISK" in
  *[0-9])
    EFI_PART="${DISK}p1"
    ROOT_PART="${DISK}p2"
    ;;
  *)
    EFI_PART="${DISK}1"
    ROOT_PART="${DISK}2"
    ;;
esac

[ -b "$EFI_PART" ] && [ -b "$ROOT_PART" ] || { echo "Partitions not found: $EFI_PART $ROOT_PART" >&2; exit 1; }

echo "Formatting partitions..."
mkfs.fat -F32 -n HLD_EFI "$EFI_PART"
mkfs.ext4 -F -L HLD_ROOT "$ROOT_PART"

mkdir -p /mnt
mount "$ROOT_PART" /mnt
mkdir -p /mnt/boot/efi
mount "$EFI_PART" /mnt/boot/efi

echo "Copying HLD system to /mnt..."
entries=()
total_kb=0
for entry in /*; do
  name="${entry#/}"
  case "$name" in
    dev|proc|sys|run|tmp|mnt|live|lost+found) continue ;;
  esac
  entries+=("$name")
  read -r size_kb _ < <(du -sk "$entry")
  total_kb=$((total_kb + size_kb))
done

# bsdtar preserves hard links and metadata, unlike BSD cp -a.
(
  cd /
  bsdtar --acls --xattrs -cpf - "${entries[@]}" |
    bsdtar --acls --xattrs -xpf - -C /mnt
) &
copy_pid=$!
trap 'kill "$copy_pid" 2>/dev/null || true; wait "$copy_pid" 2>/dev/null || true; umount -R /mnt 2>/dev/null || true; exit 1' INT TERM
while kill -0 "$copy_pid" 2>/dev/null; do
  read -r copied_kb _ < <(du -sk /mnt)
  if (( total_kb > 0 )); then
    percent=$((copied_kb * 100 / total_kb))
    (( percent > 99 )) && percent=99
    printf "PROGRESS %d\n" "$((10 + percent * 70 / 100))"
  fi
  sleep 2
done
if ! wait "$copy_pid"; then
  echo >&2
  echo "Failed to copy the HLD system." >&2
  umount -R /mnt 2>/dev/null || true
  exit 1
fi
trap - INT TERM
echo 'PROGRESS 80'

mkdir -p /mnt/{dev,proc,sys,run,tmp,mnt,var/tmp,var/cache}
chmod 1777 /mnt/tmp /mnt/var/tmp
chmod 0755 /mnt/{dev,proc,sys,run,mnt,var/cache}

# Remove unexpected group/world write bits on system directories and files
find /mnt/etc /mnt/usr /mnt/var -xdev ! -type l \
  ! -path /mnt/var/tmp ! -path '/mnt/var/tmp/*' \
  -perm /0022 -exec chmod go-w {} +

# Ensure setuid root ownership on privilege tools
for bin in \
  /mnt/usr/bin/su \
  /mnt/usr/bin/passwd \
  /mnt/usr/bin/chfn \
  /mnt/usr/bin/chsh \
  /mnt/usr/bin/newgrp \
  /mnt/usr/bin/unix_chkpwd \
  /mnt/usr/bin/doas; do
  if [ -e "$bin" ]; then
    chown 0:0 "$bin"
    chmod 4755 "$bin"
  fi
done
if [ -e /mnt/usr/libexec/dbus-daemon-launch-helper ]; then
  chown 0:messagebus /mnt/usr/libexec/dbus-daemon-launch-helper 2>/dev/null || chown 0:18 /mnt/usr/libexec/dbus-daemon-launch-helper
  chmod 4750 /mnt/usr/libexec/dbus-daemon-launch-helper
fi

ROOT_UUID="$(blkid -s UUID -o value "$ROOT_PART")"
EFI_UUID="$(blkid -s UUID -o value "$EFI_PART")"

cat >/mnt/etc/fstab <<EOF
UUID=$ROOT_UUID  /          ext4  defaults,noatime          0 1
UUID=$EFI_UUID   /boot/efi  vfat  umask=0077                0 2
proc             /proc      proc  nosuid,noexec,nodev       0 0
sysfs            /sys       sysfs nosuid,noexec,nodev       0 0
devtmpfs         /dev       devtmpfs mode=0755,nosuid       0 0
devpts           /dev/pts   devpts gid=5,mode=0620          0 0
tmpfs            /run       tmpfs mode=0755,nosuid,nodev    0 0
tmpfs            /tmp       tmpfs mode=1777,nosuid,nodev    0 0
EOF

echo "$HOSTNAME_VAL" > /mnt/etc/hostname
cat >/mnt/etc/hosts <<EOF
127.0.0.1 localhost $HOSTNAME_VAL
::1       localhost $HOSTNAME_VAL
EOF
printf '# Managed by dhcpcd\n' > /mnt/etc/resolv.conf

if [ -d /mnt/etc/sv/agetty-ttyS0 ]; then
  cat >/mnt/etc/sv/agetty-ttyS0/run <<'EOF'
#!/bin/sh
export PATH=/usr/bin:/usr/sbin:/bin:/sbin
if grep -qw "hld.live" /proc/cmdline 2>/dev/null || [ ! -x /usr/bin/login ]; then
  cd /root 2>/dev/null || true
  exec /usr/bin/agetty --noclear -n -l /usr/bin/bash 115200 ttyS0 xterm
else
  exec /usr/bin/agetty --noclear 115200 ttyS0 xterm
fi
EOF
  chmod 0755 /mnt/etc/sv/agetty-ttyS0 /mnt/etc/sv/agetty-ttyS0/run
fi

if [ -n "$ROOT_PW" ]; then
  printf 'root:%s\n' "$ROOT_PW" | chpasswd -R /mnt
else
  passwd -R /mnt -l root >/dev/null 2>&1 || true
fi

for grp in wheel:10 audio:17 video:24 render:27 input:97 seat:98; do
  gname="${grp%%:*}"
  gid="${grp#*:}"
  grep -q "^${gname}:" /mnt/etc/group || groupadd -R /mnt -g "$gid" "$gname"
done
if ! grep -q "^${USERNAME}:" /mnt/etc/passwd; then
  useradd -R /mnt -m -G wheel,audio,video,render,input,seat -s /usr/bin/bash "$USERNAME"
fi
if [ -n "$USER_PW" ]; then
  printf '%s:%s\n' "$USERNAME" "$USER_PW" | chpasswd -R /mnt
else
  passwd -R /mnt -l "$USERNAME" >/dev/null 2>&1 || true
fi

echo 'PROGRESS 90'
echo "Installing Limine bootloader..."
mkdir -p /mnt/boot/efi/EFI/HLD /mnt/boot/efi/EFI/BOOT /mnt/boot/limine
if [ -x /mnt/usr/bin/hld-sync-boot ]; then
  /mnt/usr/bin/hld-sync-boot /mnt
else
  cp /mnt/boot/vmlinuz /mnt/boot/efi/EFI/HLD/vmlinuz
  cp /mnt/boot/initramfs.img /mnt/boot/efi/EFI/HLD/initramfs.img
fi
cp /usr/share/limine/BOOTX64.EFI /mnt/boot/efi/EFI/HLD/BOOTX64.EFI
cp /usr/share/limine/BOOTX64.EFI /mnt/boot/efi/EFI/BOOT/BOOTX64.EFI

cat >/mnt/boot/efi/EFI/HLD/limine.conf <<EOF
timeout: 3

/HLD
    protocol: linux
    kernel_path: boot():/EFI/HLD/vmlinuz
    module_path: boot():/EFI/HLD/initramfs.img
    cmdline: root=UUID=$ROOT_UUID ro
EOF
cp /mnt/boot/efi/EFI/HLD/limine.conf /mnt/boot/efi/EFI/BOOT/limine.conf
cp /mnt/boot/efi/EFI/HLD/limine.conf /mnt/boot/limine/limine.conf


sync
umount /mnt/boot/efi
umount /mnt

echo
echo "PROGRESS 100"
echo "HLD installed successfully! You can reboot now."
