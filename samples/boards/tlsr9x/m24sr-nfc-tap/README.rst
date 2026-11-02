Dynamic NFC/RFID tag IC with EEPROM (NFC Forum Type 4 Tag) and I²C interface demo
#################################################################################

The demo application shows functionality of dynamic *NFC/RFID*.
These parts are ICs with 2-, 4-, 16-, or 64-Kbit *EEPROM* and have I²C interface.
Supported ICs are: *M24SR02-Y*, *M24SR04-Y*, *M24SR16-Y*, *M24SR64-Y*.
To check tag next evaluation board can be used `ANT7-T-M24SR64 <https://www.st.com/resource/en/user_manual/um2053-14-mm-x-14-mm-antenna-reference-board-for-the-m24sr64y-dual-interface-eeprom-stmicroelectronics.pdf>`_ .

Building and flashing (*tl7218x*)
*********************************

.. code-block:: bash

	rm -rf build_*
	west build -b tl7218x -d build_nfc samples/boards/tlsr9x/m24sr-nfc-tap
	west flash --erase -d build_nfc

HW connection
*************

For details refer to generated .dts file *build_nfc/zephyr/zephyr.dts*

In case of *tl7218x*

.. code-block:: dts

	m24sr_matter: m24sr {
	    compatible = "m24sr";
	    i2c-bus = < &i2c >;
	    dis-port = < &gpioe >;
	    dis-port-pin = < 0x4 >;
	    gpo-port = < &gpioe >;
	    gpo-port-pin = < 0x5 >;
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

- *CTL DIS, pin 1 for SO8* - PE4
- *ISR GPO, pin 7 for SO8* - PE5
- *I2C SCL, pin 6 for SO8* - PE6
- *I2C SDA, pin 5 for SO8* - PE7

Don't forget to also connect ground and power supply 3.3V

NFC data exchange demo
**********************

After application startup console output is the next:

.. code-block:: console

	*** Booting Zephyr OS build tl_v1.6.0-v4.1.0-10-g983bf06d31d4 ***
	I: nfc inited. use 'nfc tools' application...

On phone install `NFC Tools <https://play.google.com/store/apps/details?id=com.wakdev.wdnfc>`_ application.

1. Start *NFC Tools* application and select READ tab.
2. Approach phone to NFC tag and check tag data. You should see text/ plain record "use 'nfc tool' application..."

	In console:

	.. code-block:: console

		I: session started
		I: outcome ndef
		I: session finished

3. Select WRITE tab. Press Add a record. As example select Text and enter text "Hello!". Press OK.
4. Press Write and approach phone to tag.

	In console:

	.. code-block:: console

		I: session started
		I: outcome ndef
		I: income ndef
		I: 00 0d d1 01 09 54 02 65 |.....T.e
		I: 6e 48 65 6c 6c 6f 21    |nHello!
		I: session finished
