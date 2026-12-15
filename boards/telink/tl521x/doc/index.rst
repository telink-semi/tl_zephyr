.. _tl5218x:

Telink TL5218X
#####################

Overview
********

The TL5218X Generic Starter Kit is a hardware platform which
can be used to verify the Telink TLx series chipset and develop applications
for several 2.4 GHz air interface standards including Bluetooth LE, Zigbee, RF4CE,
Thread, Matter, and 2.4GHz proprietary standard.

.. figure:: img/TL5218X-EVB-TOP.jpg
     :align: center
     :alt: TL5218X

Hardware
********

The TL5218X SoC integrates a powerful 32-bit RISC-V MCU, DSP, 2.4 GHz ISM Radio, 256 KB SRAM
(128 KB retention-capable SRAM and 128 KB non-retention SRAM), external Flash memory,
24-bit ADC, PWM, flexible IO interfaces, and other peripheral blocks required for advanced
IoT applications.

.. figure:: img/tl5218_block_diagram.png
     :align: center
     :alt: TL5218X_SOC

The TL5218X default board configuration provides the following hardware components:

- RF conducted antenna
- External SPI flash: 2 MB or 4 MB depending on the board variant (EVK64D 2 MB, EVK40D 4 MB)
- Chip reset button
- USB Type-C interface
- 4-wire JTAG
- 4 LEDs, 4 user keys and a 2x2 key matrix
- Stereo line-out

Supported Features
==================

The Zephyr TL5218X board configuration supports the following hardware features:

+----------------+------------+------------------------------+
| Interface      | Controller | Driver/Component             |
+================+============+==============================+
| PLIC           | on-chip    | interrupt_controller         |
+----------------+------------+------------------------------+
| RISC-V Machine | on-chip    | timer                        |
| Timer (32 KHz) |            |                              |
+----------------+------------+------------------------------+
| PINCTRL        | on-chip    | pinctrl                      |
+----------------+------------+------------------------------+
| GPIO           | on-chip    | gpio                         |
+----------------+------------+------------------------------+
| UART           | on-chip    | serial                       |
+----------------+------------+------------------------------+
| PWM            | on-chip    | pwm                          |
+----------------+------------+------------------------------+
| TRNG           | on-chip    | entropy                      |
+----------------+------------+------------------------------+
| FLASH (MSPI)   | on-chip    | flash                        |
+----------------+------------+------------------------------+
| RADIO          | on-chip    | Bluetooth,                   |
|                |            | ieee802154, OpenThread       |
+----------------+------------+------------------------------+
| SPI (Master)   | on-chip    | spi                          |
+----------------+------------+------------------------------+
| I2C (Master)   | on-chip    | i2c                          |
+----------------+------------+------------------------------+
| ADC            | on-chip    | adc                          |
+----------------+------------+------------------------------+
| USB (device)   | on-chip    | usb_dc                       |
+----------------+------------+------------------------------+
| AES            | on-chip    | mbedtls                      |
+----------------+------------+------------------------------+
| PKE            | on-chip    | mbedtls                      |
+----------------+------------+------------------------------+

Board supports power-down modes: suspend and deep-sleep. For deep-sleep mode 128 KB of
retention SRAM is available.

Board supports HW cryptography acceleration (AES and ECC till 256 bits). MbedTLS interface is used as cryptography front-end.

.. note::
   To support "button" example project PD6-KEY3 (J5-13, J5-14) jumper needs to be removed and KEY3 (J5-13) should be connected to GND (J3-30) externally.

   For the rest example projects use the default jumpers configuration.

Limitations
-----------

- Maximum 3 GPIO ports could be configured to generate external interrupts simultaneously. All ports should use different IRQ numbers.
- DMA mode is not supported by I2C, SPI and Serial Port.
- SPI Slave mode is not implemented.
- I2C Slave mode is not implemented.
- Bluetooth is not compatible with deep-sleep mode. Only suspend is allowed when Bluetooth is active.
- USB working only in active mode (No power down supported).
- During deep-sleep all GPIO's are in Hi-Z mode.
- Shell is not compatible with sleep modes.

Default configuration and IOs
=============================

System Clock
------------

The TL5218X board is configured to use the 24 MHz external crystal oscillator
with the on-chip PLL/DIV generating the 144 MHz system clock.
The following values can be assigned to the system clock in the board DTS file
(``boards/telink/tl521x/tl5218x-common.dtsi``):

- 24000000
- 48000000
- 72000000
- 144000000

.. code-block::

   &cpu0 {
       clock-frequency = <144000000>;
   };

PINs Configuration
------------------

The TL5218X SoC has six GPIO controllers (PORT_A to PORT_F), and the following are
currently enabled:

- LED red: PA3, LED blue: PA4, LED white: PA0, LED green: PA2
- User KEY1: PC2, KEY2: PC3, KEY3: PA1, KEY4: PB2
- 2x2 key matrix: columns PA1/PB2, rows PC2/PC3

Peripheral's pins on the SoC are mapped to the following GPIO pins in the
``boards/telink/tl521x/tl5218x-common.dtsi`` file:

- UART0 TX: PB5, RX: PB6
- PWM Channel 0: PA2
- GSPI CS: PE4, CLK: PE5, MISO: PE6, MOSI: PE7
- I2C SCL: PD3, SDA: PD2

Serial Port
-----------

The TL5218X SoC has 1 UART. The Zephyr console output is assigned to UART0.
The default settings are 115200 8N1.

USB COM Port (ACM) as Serial Port Configuration
-----------------------------------------------

To use the USB COM port (ACM) instead of UART, follow these steps:

1. Add the following configuration to your project:

.. code-block:: none

    CONFIG_LOG=y
    CONFIG_USB_DEVICE_STACK=y
    CONFIG_USB_DEVICE_INITIALIZE_AT_BOOT=n
    CONFIG_USB_CDC_ACM_LOG_LEVEL_OFF=y

2. Include the following overlay configuration:

.. code-block:: dts

    / {
        chosen {
            zephyr,console = &cdc_acm_uart0;
            zephyr,shell-uart = &cdc_acm_uart0;
        };
    };

    &zephyr_udc0 {
        cdc_acm_uart0: cdc_acm_uart0 {
            compatible = "zephyr,cdc-acm-uart";
        };
    };

3. Connect the USB cable to your device. A new ACM serial device should appear in your system (e.g., ``/dev/ttyACM0`` on Linux or a COM port on Windows).
4. Use your preferred terminal application (like ``minicom``, ``screen``, or ``PuTTY``) to connect to the newly detected ACM serial device.

5. In your source code, ensure the following header is included and the USB device stack is initialized:

.. code-block:: c

    #ifdef CONFIG_USB_DEVICE_STACK
    #include <zephyr/usb/usb_device.h>
    #endif
    #ifdef CONFIG_USB_DEVICE_STACK
    usb_enable(NULL);
    #endif

Programming and debugging
*************************

Building
========

.. important::

   These instructions assume you've set up a development environment as
   described in the ``Zephyr Getting Started Guide``_.

To build applications using the default RISC-V toolchain from Zephyr SDK, just run the west build command.
Here is an example for the "hello_world" application.

.. code-block:: console

   # From the root of the zephyr repository
   west build -b tl5218x samples/hello_world

Open a serial terminal with the following settings:

- Speed: 115200
- Data: 8 bits
- Parity: None
- Stop bits: 1

Flash the board, reset and observe the following messages on the selected
serial port:

.. code-block:: console

   *** Booting Zephyr OS build zephyr-v3.3.0-xxxx-xxxxxxxxxxxxx  ***
   Hello World! tl5218x


Flashing
========

To flash the TL5218X board see the sources below:

- ``Burning and Debugging Tools for all Series``_

.. It is also possible to use the west flash command. Download BDT tool for Linux `Burning and Debugging Tools for Linux`_ or
.. `Burning and Debugging Tools for Windows`_ and extract archive into some directory you wish TELINK_BDT_BASE_DIR

.. - Now you should be able to run the west flash command with the BDT path specified (TELINK_BDT_BASE_DIR).

.. .. code-block:: console

..    west flash --bdt-path=$TELINK_BDT_BASE_DIR --erase

.. - You can also run the west flash command without BDT path specification if TELINK_BDT_BASE_DIR is in your environment (.bashrc).

.. .. code-block:: console

..    export TELINK_BDT_BASE_DIR="/opt/telink_bdt/"


References
**********

.. target-notes::

.. _Burning and Debugging Tools for all Series: https://wiki.telink-semi.cn/wiki/IDE-and-Tools/Burning-and-Debugging-Tools-for-all-Series/
.. _Burning and Debugging Tools for Linux: https://wiki.telink-semi.cn/tools_and_sdk/Tools/BDT/Telink_libusb_BDT-Linux-X64-V1.6.0.zip
.. _Burning and Debugging Tools for Windows: https://wiki.telink-semi.cn/tools_and_sdk/Tools/BDT/BDT.zip
.. _Zephyr Getting Started Guide: https://docs.zephyrproject.org/latest/getting_started/index.html
