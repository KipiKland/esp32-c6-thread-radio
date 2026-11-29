# ESP32-C6 Thread radio for Home Assistant

This project aims to replace a **Home Assistant Connect ZBT-2 configured for Thread** with an **Espressif ESP32-C6-DevKitM-1**. The firmware turns the board into an OpenThread Radio Coprocessor (RCP). The ESP32-C6 sends and receives Thread packets over its IEEE 802.15.4 radio. Home Assistant Green or Yellow runs OpenThread Border Router (OTBR), which connects the Thread network to your home network. [OpenThread Border Router guide](https://openthread.io/guides/border-router)

## Flash the board

1. Connect the board's USB-C port labeled **UART** to your computer with a USB data cable.
2. From the repository root, run the following PlatformIO command. Replace `COM7` with the board's USB-to-UART serial port on your computer.

   ```sh
   pio run -e esp32-c6-devkitm-1 -t upload --upload-port COM7
   ```

## Connect to Home Assistant Green or Yellow

1. Plug a standard **USB-A to USB-C data cable** into a USB-A port on your Home Assistant Green or Yellow. Plug the USB-C end into the ESP32-C6 port labeled **UART**. This port carries the radio traffic and powers the board. The board's other USB-C port provides diagnostic logs.
2. In Home Assistant, open **Settings > Apps** and install **OpenThread Border Router** if needed.
3. In the app's **Configuration** tab, select the serial device for the ESP32-C6 USB-to-UART bridge. Set the baud rate to **460800** and turn **hardware flow control off**.
4. Save the configuration and start or restart the app. Check its **Log** tab to confirm it can communicate with the radio. [Home Assistant OTBR app documentation](https://github.com/home-assistant/apps/blob/master/openthread_border_router/DOCS.md)
