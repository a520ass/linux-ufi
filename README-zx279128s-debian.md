# ZX279128S Debian armel kernel (Linux 7.3.0-rc5)

This branch is based on [ghahramani/linux `h3600-linux-rfc`]
(https://github.com/ghahramani/linux/tree/h3600-linux-rfc), which already provides
an upstream-style ZX279128S SoC port plus the ZXHN H3600 board. On top of that
baseline this branch adds the three ZTE boards ported from OpenWrt and the
Debian-side bits needed to boot a USB ext4 rootfs.

## Boards supported

| Board | SoC | Storage | WiFi | DTB |
|---|---|---|---|---|
| ZXHN H3600 | ZX279128S | SPI-NAND | MT7915 (PCIe) | `zx279128s-zte-zxhn-h3600.dtb` |
| ZXHN GM630 | ZX279128S | 256 MiB parallel NAND | MT7603EN + MT7613AEN | `zx279128s-zte-gm630.dtb` |
| F673AV9A | ZX279128S | 256 MiB SPI-NAND | MT7603EN + MT7613AEN | `zx279128s-zte-f673av9a.dtb` |
| F653GV9 | ZX279127 | 256 MiB SPI-NAND | none | `zx279128s-zte-f653gv9.dtb` |

## What was added on top of the 7.3 baseline

1. `arm: of: add CMDLINE_OVERRIDE` — per-device-tree `chosen/bootargs-override`,
   because ZTE U-Boot restores uneditable bootargs on every boot.
2. `ARM: zte: zx279128s: enable ACP` — programs the Cortex-A9 ACP window so the
   WiFi PCIe DMA is cache-coherent (goes with `dma-coherent` on the pcie nodes).
3. `ARM: dts: zte: add GM630 / F673AV9A / F653GV9` — board DTS ported from
   OpenWrt and adapted to the 7.3 dtsi bindings (PCIe PHY via `zte,crm`,
   generic `snps,dwc2`, standard pl011 UART).
4. `zx279128s: config generator + Debian armel .config` — single-platform
   (`ARCH_ZTE`, no `multi_v7`), USB/network/storage boot chain built-in,
   USB serial / ACM / RNDIS / USB net adapters as modules, GCC 11 compatible.

## Rootfs on USB ext4 (PARTUUID)

All three new boards use `chosen/bootargs-override` with a PARTUUID root:

```
console=ttyAMA0,115200n8 root=PARTUUID=12345678-01 rootfstype=ext4 rw rootwait earlycon=pl011,0x94404000
```

**Before use**, replace the placeholder `12345678-01` in the board DTS with the
real PARTUUID of your USB ext4 partition (`blkid /dev/sdX1`; MBR disks use
`<8-hex-disk-signature>-<partno>`, GPT disks use the full GUID). `rootwait` is
required because USB enumerates asynchronously. `PARTUUID=` is resolved by the
kernel's `early_lookup_bdev()` directly — no initramfs is needed.

## Build (Debian armel, Ubuntu 22.04 / GCC 11 OK)

```bash
# regenerate .config (optional; a ready .config is committed)
bash scripts/adapt/apply_config.sh .

make ARCH=arm CROSS_COMPILE=arm-linux-gnueabi- -j$(nproc) zImage dtbs modules
```

The generator disables `CONFIG_LD_DEAD_CODE_DATA_ELIMINATION` and
`CONFIG_WERROR` for GCC 11 compatibility (GCC 11 does not support function-level
`__attribute__((retain))`, which 6.18+/7.3 use on `__bpf_kfunc` functions).

## Verified

Built with `arm-linux-gnueabi-gcc 13.3.0` (Ubuntu 24.04 host): `zImage` plus
four ZTE dtbs and all `=m` USB modules. GCC 11 compatibility is handled by the
config above.
