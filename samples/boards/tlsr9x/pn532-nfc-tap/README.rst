Near Field Communication (NFC) controller demo
##############################################

The demo application shows functionality *NFC/RFID* reader in passive tag emulator mode with ISO/IEC 7816-4 APDU exchange.
As HW connection I\ :sup:`2`\ C interface is used, with IRQ input and reset output pins.
Supported IC is `PN532 <https://www.nxp.com/docs/en/nxp/data-sheets/PN532_C1.pdf>`_ .
To check tag next evaluation board can be used `PN532 NFC RFID Module <https://www.elechouse.com/elechouse/images/product/PN532_module_V3/PN532_%20Manual_V3.pdf>`_ .

Building and flashing (*tl7218x*)
*********************************

.. code-block:: bash

	rm -rf build_*
	west build -b tl7218x -d build_nfc samples/boards/tlsr9x/pn532-nfc-tap
	west flash --erase -d build_nfc

HW connection
*************

For details refer to generated .dts file *build_nfc/zephyr/zephyr.dts*

In case of *tl7218x*

.. code-block:: dts

	pn532_matter: pn532 {
	    compatible = "pn532";
	    i2c-bus = < &i2c >;
	    isr-port = < &gpioe >;
	    isr-port-pin = < 0x5 >;
	    rst-port = < &gpioe >;
	    rst-port-pin = < 0x4 >;
	};

	i2c: i2c@80140280 {
	    compatible = "telink,tlx-i2c";
	    reg = < 0x80140280 0x40 >;
	    #address-cells = < 0x1 >;
	    #size-cells = < 0x0 >;
	    status = "okay";
	    clock-frequency = < 0x61a80 >;
	    pinctrl-0 = < &i2c_scl_pe6_default &i2c_sda_pe7_default >;
	    pinctrl-names = "default";
	    phandle = < 0x17 >;
	};

So we have:

- *RSTO* - PE4
- *IRQ* - PE5
- *SCL* - PE6
- *SDA* - PE7

Don't forget to also connect ground and power supply 3.3V

NFC data exchange demo
**********************

Since this driver implemented to support Matter NFC commissioning the easiest way is to use chip-tool.

- Install NFC software on PC, Required HW `ACR122U <https://www.acs.com.hk/en/download-manual/418/TSP-ACR122U-3.06.pdf>`_ .

	- Check ACR122U connection

		.. code-block:: console

			lsusb
			...
			Bus 003 Device 018: ID 072f:2200 Advanced Card Systems, Ltd ACR122U
			...

	- Install required packages

		.. code-block:: console

			sudo apt update
			sudo apt install libpcsclite-dev pcscd pcsc-tools

	- Turn off Linux builtin drivers, create file: /etc/modprobe.d/blacklist-nfc.conf

		.. code-block:: console

			blacklist pn533_usb
			blacklist pn533
			blacklist nfc

	- Reboot

	- Check reader functionality (pcsc_scan)

		.. code-block:: console

			pcsc_scan
			PC/SC device scanner
			V 1.7.3 (c) 2001-2024, Ludovic Rousseau <ludovic.rousseau@free.fr>
			Using reader plug'n play mechanism
			Scanning present readers...
			0: ACS ACR122U PICC Interface 00 00

			Tue Nov 10 16:25:11 2026
			 Reader 0: ACS ACR122U PICC Interface 00 00
			  Event number: 0
			  Card state: Card removed,
			...

- Build Matter chip-tool (From examples/chip-tool directory of Matter root).

	.. code-block:: console

		rm -rf out
		gn gen out --args="chip_enable_nfc_based_commissioning=true"
		ninja -C out

- After flashing FW run application.

	.. code-block:: console

		D: pn532 pn532_init_workq
		*** Booting Zephyr OS build tl_v1.6.0-v4.1.0-14-g2c048f4651ea ***
		I: application started
		D: pn532 pn532_init
		D: pn532 pn532_reset
		D: pn532 pn532_probe
		I: pn532 fw version: 1.6 support: 0x07
		D: pn532 init ok
		D: pn532 pn532_set_callback
		I: nfc waiting chip-tool...

- Put reader ACR122U close to PN532 NFC RFID Module.

	.. code-block:: console

		I: nfc session started

- Run chip-tool.

	.. code-block:: console

		I: nfc apdu received
		I: 00 a4 04 0c 09 a0 00 00 |........
		I: 09 09 8a 77 e4 01 00    |...w...
		I: select received
		D: pn532 pn532_send
		D: pn532 send ok
		I: nfc apdu sent
		I: nfc apdu received
		I: 80 20 00 62 62 04 00 00 |. .bb...
		I: 00 14 9b c8 0a 66 4f 47 |.....fOG
		I: ed ab 59 a6 f8 01 20 5c |..Y... \
		I: 63 00 00 15 30 01 20 c9 |c...0. .
		I: 8b 95 45 f9 1d ac 28 46 |..E...(F
		I: 75 52 a1 18 52 fe 80 0b |uR..R...
		I: 30 b9 de e0 77 4d 09 fb |0...wM..
		I: 49 10 c7 71 fe f9 e8 25 |I..q...%
		I: 02 b2 3c 24 03 00 28 04 |..<$..(.
		I: 35 05 25 01 f4 01 25 02 |5.%...%.
		I: 2c 01 25 03 a0 0f 24 04 |,.%...$.
		I: 16 24 05 0c 26 06 00 00 |.$..&...
		I: 07 01 24 07 01 18 18 fa |..$.....
		I: nfc session finished
		I: nfc session started

So here we can see:

- Reception Select APDU with Matter AID: 00 a4 04 0c 09 a0 00 00 09 09 8a 77 e4 01 00
- Response to Select
- Reception Matter PBKDFParamRequest: 80 20 00 62 62 04 00 00 00 14 9b c8 0a 66 4f 47 ...

Next commissioning process is not implemented here so chip-tool finishes with error. This demo is just for testing ISO/IEC 7816-4 APDU exchange with chip-tool.
