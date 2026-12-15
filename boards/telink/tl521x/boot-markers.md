# TL521X boot-time markers (optional)

Two GPIO markers that make the secure-boot chain measurable with a logic
analyzer. They are **not** part of the normal build: add the snippets below
manually when you need to measure.

| marker | where | meaning |
|---|---|---|
| PA2 (green LED) | tl_zephyr + tl_mcuboot | high from the first MCUboot instruction until `main()`; width = boot ROM + MCUboot startup |
| PA4 | tl_mcuboot | high while `bootutil_img_validate()` runs; width = image hash + signature verification |

PA2 is also re-driven in `soc_early_init_hook()`, after
`gpio_shutdown(GPIO_ALL)` releases the port-A pads, so the level does not
drop between `start.S` and `main()`.

With `CONFIG_BOOT_TELINK_PARALLEL_VERIFY=y` the PA4 window covers the PKE
signature check and the DMA/HASH recomputation running in parallel.

## tl_zephyr

`soc/telink/tlx/telink_tl521x/start.S`, first instructions of `start:`:

```c
		/*
		 * Profiling marker: this is the first instruction executed out of the
		 * MCUboot image (entry only contains "j start"), so the PA2 rising
		 * edge marks "power-on + boot ROM time -> MCUboot code start".
		 * GPIO base 0x80140c00, port A offsets:
		 *   0x02 oen, 0x04 out_set, 0x06 actas_gpio
		 * Only t0/t1/t2 are touched, all of them are reloaded right below.
		 */
		li    t0, 0x80140c00
		li    t1, 0x04
		sb    t1, 0x04(t0)              /* preload output data high */
		lbu   t2, 0x06(t0)              /* enable GPIO function of PA2 */
		or    t2, t2, t1
		sb    t2, 0x06(t0)
		lbu   t2, 0x02(t0)              /* enable the PA2 output */
		andi  t2, t2, -5
		sb    t2, 0x02(t0)              /* PA2 rises here */
```

`soc/telink/tlx/telink_tl521x/soc.c`, in `soc_early_init_hook()` right after
the `gpio_shutdown(GPIO_ALL)` block:

```c
	/*
	 * PA2 profiling marker: gpio_shutdown() releases every port-A pad to
	 * high-Z and drops the level driven by start.S. Re-drive PA2 here so
	 * the marker stays high until MCUboot main() clears it.
	 */
	reg_gpio_pa_out_set = 0x04;  /* PA2 output data = 1, no edge yet */
	reg_gpio_pa_gpio   |= 0x04;  /* PA2 function = GPIO */
	reg_gpio_pa_oen    &= ~0x04; /* PA2 output enabled */
```

## tl_mcuboot

`boot/zephyr/main.c`: add `#include <reg_include/gpio_reg.h>` and clear the
marker at the beginning of `main()`:

```c
#if defined(CONFIG_SOC_RISCV_TELINK_TL521X)
    reg_gpio_pa_out_clear = 0x04;   /* PA2: MCUboot reached main() */
#else
    reg_gpio_pc_out_clear = 0x02;   /* PC1: MCUboot reached main() */
#endif
```

`boot/bootutil/src/image_validate.c`: add the same include and bracket
`bootutil_img_validate()`:

```c
#if defined(CONFIG_SOC_RISCV_TELINK_TL521X)
    reg_gpio_pa_out_set = 0x10;  /* PA4 high: verification window starts */
    reg_gpio_pa_gpio   |= 0x10;
    reg_gpio_pa_oen    &= ~0x10;
#else
    reg_gpio_pc_out_set = 0x08;  /* PC3 high: verification window starts */
    reg_gpio_pc_gpio   |= 0x08;
    reg_gpio_pc_oen    &= ~0x08;
#endif
```

and at the `out:` label:

```c
#if defined(CONFIG_SOC_RISCV_TELINK_TL521X)
    reg_gpio_pa_out_clear = 0x10;  /* PA4 low: verification window ends */
#else
    reg_gpio_pc_out_clear = 0x08;  /* PC3 low: verification window ends */
#endif
```

## Reference measurements

TL5218x, 1.5 MB Matter/Zigbee image, ECDSA P-256, DSLogic U2Basic at 5 MHz:

| configuration | PA4 high time |
|---|---|
| sequential verify, 72 MHz | 404 ms |
| parallel verify, 144 MHz | 211 ms |
