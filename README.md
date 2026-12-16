# Gear2_kernel

Custom Linux Kernel (Exynos 3.4.39) for **Samsung Gear 2 / Gear 2 Neo** (SM-R380 / SM-R381).

Based on [Biktorgj/Android_b2_Kernel](https://github.com).

## Key Modifications
* **Wi-Fi (`bcmdhd`):** Added board WLAN definitions (`board-b2-wlan.c`), SDIO IDs, and updated driver compatibility.
* **Display:** Adjustments to `s6e63j0x03` MIPI LCD backlight driver.
* **Memory:** Tweaks to `zram` and `zsmalloc`.
* **Platform & Core:** Updates to `universal3250` board files, ARM setup, and kernel module handling.

## Build Instructions

```bash
export ARCH=arm
export CROSS_COMPILE=/path/to/arm-eabi-

# Configure (replace with your defconfig if needed)
make menuconfig

# Compile zImage
make -j\$(nproc)
```

The compiled kernel image will be located at `arch/arm/boot/zImage`.

## License
This project is licensed under the **GNU General Public License v2.0** — see the [COPYING](COPYING) file for details.
