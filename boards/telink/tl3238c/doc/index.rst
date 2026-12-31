Telink TL3238C EVB
##################

Overview
********

Telink TL3238C evaluation board (C1T401A20, QFN40, built-in 1 MB flash (E10)).

.. figure:: img/TL3238C-EVB-TOP.jpg
     :align: center
     :alt: TL3238C

.. figure:: img/tl3238c_block_diagram.png
     :align: center
     :alt: TL323x family block diagram

     TL323x family block diagram (datasheet DS-TL323x-EN v0.8.3, Figure 1-1)

Supported Features
==================

* GPIO
* UART
* I2C
* SPI / GSPI
* PWM
* ADC

Limitations
***********

KEY1..KEY4 are wired as a 2x2 matrix (rows PC0/PC1, columns PC2/PC3, no
diodes). Pressing a key shorts one row to one column, so a key cannot be
read as a single pulled-up input. The devicetree keeps them as plain
``gpio-keys`` (``sw0``..``sw3``) to match the TL3238X board; software that
needs the key states must scan the matrix (drive one column low, then read
the rows).
