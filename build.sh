#!/bin/bash
set -e

VM_ID="100"
PROXMOX_IP="192.168.1.99"
DISK_SIZE_MB=512          # Match your LVM disk size exactly
IMG="efi_disk.img"
MNT=$(mktemp -d)

# 1. Build (Runs as normal user)
make clean && make

# Run steps 2-7 as sudo by passing a bash block
# We export the variables so the sudo subshell can read them
export IMG DISK_SIZE_MB MNT

sudo -E bash -e << 'EOF'
  # 2. Create image at full disk size
  dd if=/dev/zero of=$IMG bs=1M count=$DISK_SIZE_MB status=progress

  # 3. GPT + EFI System Partition
  sgdisk --clear \
         --new=1:0:0 \
         --typecode=1:ef00 \
         --change-name=1:"EFI System" \
         $IMG

  # 4. Attach loop device
  LOOP=$(losetup --find --show --partscan $IMG)
  echo "Attached: $LOOP"

  # 5. Format partition (p1, not the whole device)
  mkfs.fat -F 32 -n "EFI" ${LOOP}p1

  # 6. Mount and install binary
  mount ${LOOP}p1 $MNT
  mkdir -p $MNT/EFI/BOOT
  cp main.efi $MNT/EFI/BOOT/BOOTX64.EFI
  echo "Installed: $(ls -lh $MNT/EFI/BOOT/BOOTX64.EFI)"

  # 7. Teardown
  umount $MNT
  rmdir $MNT
  losetup -d $LOOP
EOF

# 8. Write to Proxmox (Runs as normal user)
#

ssh root@${PROXMOX_IP} "qm stop ${VM_ID}"

echo "Writing to Proxmox..."
cat $IMG | ssh root@${PROXMOX_IP} \
    "dd of=/dev/pve/vm-100-disk-2 bs=1M status=progress conv=fsync"

# 10. Cleanup and boot (Runs as normal user)
rm -f $IMG
echo "Done — starting VM..."
ssh root@${PROXMOX_IP} "qm start ${VM_ID}"
