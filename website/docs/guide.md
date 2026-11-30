# How-to Guide

## Get microcontroller

To get started with Pico ASHA, you will need a [Raspberry Pi Pico W or Pico 2W](https://www.raspberrypi.com/products/raspberry-pi-pico/) microcontroller, 
and a Micro-USB cable to connect it to a computer.

These microcontrollers are cheap to purchase, and readily available.

!!! Warning

    There are unofficial clone "Pico" devices in the market. These may use a different 
    Bluetooth chip, and WILL NOT work with Pico ASHA.

    Pico ASHA only supports the official Raspberry Pi Pico boards at this time.

## Download Pico ASHA firmware and software

Go to the [Download](download.md) page to download firmware and the GUI application.
    
## First start with GUI

!!! Note

    This is the recommended choice for first time users

!!! Note

    Make sure your hearing aids are not connected to other devices such as mobile phones. Otherwise 
    your hearing devices may fail to pair or connect


To get started using the GUI, follow the following steps: 

1. Unzip the GUI application somewhere, and launch `PicoASHAGui.exe` from the `bin` folder. It should look like:
   ![GUI not connected](screenshots/0.3.0/GUI-Not-Connected.png)

2. Plug the Micro-USB cable into the Pico, then press and hold the button labeled `BOOTSEL` while plugging 
   the other end of the cable into your computer. A 'USB drive' should appear in your file explorer

3. Copy the `UF2` file for your Pico version onto the 'USB Drive' in step `2.`. The 'USB Drive' will vanish. 
   The GUI should show a green `Connected :: <version>` label in the bottom right corner

4. Put your hearing device into its Bluetooth pairing mode. Consult the documentation for your hearing 
   device if you do not know how to do this.

5. The GUI should automatically show a pairing dialog listing the hearing devices it has found:
   ![Pairing dialog](screenshots/GUI-Pair-Dialog.png)

6. Select a hearing device in the list, and click the `Pair` button. The pair dialog will vanish while  
   pairing. If the pair is successful, the pair dialog will show again if you have a second hearing 
   device to pair

7. Once a full hearing device set has been paired, you will not have to do this again

## First start without GUI

!!! Note

    It is recommended that the GUI is used for the first time, as it can show any errors during the 
    pairing and connecting process.

!!! Note

    Make sure your hearing aids are not connected to other devices such as mobile phones. Otherwise 
    your hearing devices may fail to pair or connect

To get started without the GUI, follow the following steps:

1. Plug the Micro-USB cable into the Pico, then press and hold the button labeled `BOOTSEL` while plugging 
   the other end of the cable into your computer. A 'USB drive' should appear in your file explorer

2. Copy the `UF2` file for your Pico version onto the 'USB Drive' in step `2.`. The 'USB Drive' will vanish

3. After approximately 10 seconds, the automatic pairing process begins. The LED should be flashing

4. Put your hearing device into its Bluetooth pairing mode. Consult the documentation for your hearing 
   device if you do not know how to do this. It is recommended you only pair one at a time

5. If you have a binaural set of hearing devices, the LED will start flashing faster when one device 
   has connected. It will turn solid when both hearing devices are connected

6. Once a full hearing device set has been paired, you will not have to do this again

## Streaming audio

Once paired, streaming audio is incredibly simple. Just select `Pico-ASHA adapter` from your list of output 
sound devices in your OS. The OS volume control should be able to control the streaming audio volume 
in your hearing device.

## BOOTSEL button

Once the firmware is running, the `BOOTSEL` button on the Pico can be used without the GUI:

- **One short press**: restarts the audio stream (both hearing aids restart together). If the hearing aids
  have been disconnected, a single press reconnects them.
- **Two short presses in a row**: disconnects the hearing aids (the LED turns off), for example to use them
  with another device such as a mobile phone.
- **Press and hold for 2 seconds or more**: forgets the pairing and starts a new automatic pairing.

## Updating firmware

You can update firmware using steps 2 & 3 from the first start instructions. Your hearing devices 
will remain paired after the firmware update.

It is recommended to also download the latest GUI application with the firmware.

## GUI Guide

The GUI can provide some useful tools for diagnostics and limited control.

When connected to Pico ASHA which is connected to hearing devices, the GUI looks like:

![GUI connected](screenshots/0.3.0/GUI-Connected.png)

### Top section

The top section shows some details about the connected hearing devices such as address, name, make, model, 
etc. It also shows the current streaming volume as well as the battery level (out of 10).

This section is purely informational.

### Debug Mode

By default the GUI only shows the two hearing devices at the top and the USB Settings. Tick **Debug Mode**
(top left) to show the full interface: Send Commands, HCI Logging and the log window. The choice is remembered
the next time the GUI starts.

### Send Commands (Debug Mode)

You can currently send a few useful commands:

- **Stop/Start Audio**: Allows you to start and stop audio streaming. Mostly useful to restart the 
audio stream if it goes out of sync.

- **Enable/Disable Connections**: Allows you to disconnect the hearing devices from Pico ASHA so 
they can be connected to another device such as an Android phone.

- **Restart**: If something goes wrong, maybe restarting Pico ASHA will fix it?

- **Unpair**: Pico ASHA only supports one set of hearing devices at a time. This allows starting 
the pairing process again, potentially with a different set of hearing devices.

### USB Settings

- **UAC Version**: Select which version of the USB Audio Class to use from the drop-down list. The default
is UAC2. If you want to use Pico-ASHA with an older operating system such as Windows XP - 8,
you can switch to UAC1. Tested working on Windows XP (although the serial connection for the GUI
does not work).

- **Audio format**: Pico-ASHA offers a single format to the computer: 2 channels, 16 bit, 16000 Hz,
which is the sample rate of the ASHA codec. The operating system converts any other audio to this format,
so the Pico does not have to.

- **Volume management**: All values are in ASHA steps of 0.375 dB, from -240 to 0. Below -127 (-47.6 dB), the
hearing devices' own floor, the level is obtained by attenuating the audio digitally.

      * **Min Volume**: Level at the bottom of the OS volume slider (just above mute).

      * **Max Volume**: Level at 100% on the OS volume slider.

      * **Digital Attenuation Below**: Under this level the hearing devices' volume stays fixed and the audio
is attenuated digitally instead. Values below -127 behave like -127.

      * **Maximum Output Level**: Equal to *Digital Attenuation Below* - *Min Volume*, so 0 or more.

      * **Reference Test Gain**: Equal to *Max Volume* - *Digital Attenuation Below*, so 0 or more.

    The five values are linked, and *Min Volume* <= *Digital Attenuation Below* <= *Max Volume* always holds.
    Changing *Min Volume*, *Max Volume* or *Digital Attenuation Below* updates *Maximum Output Level* and
    *Reference Test Gain*. Changing *Maximum Output Level* moves *Digital Attenuation Below*, and changing
    *Reference Test Gain* moves *Max Volume*. If a change would break the order above, the neighbouring value
    is moved along. A new Pico-ASHA starts with UAC2, Min Volume -240, Max Volume 0 and
    Digital Attenuation Below -127. When the GUI connects to a Pico-ASHA that has already been set up,
    it shows the values in use.

!!! Note

    Windows can get confused when changing the volume range. It is recommended to restart Windows once you have decided on a range to use.

- **Update button**: Allows saving the changed USB Audio Class version and volume settings to Pico-ASHA.
Changes persist across connections.

### HCI Logging (Debug Mode)

!!! Info
    
    You only need to do this if requested.

If you are having difficulties connecting your hearing devices, I may ask that you enable HCI logging 
to provide more detailed diagnostic information.

- **Browse...**: Click this button to choose an HCI log file to create

- **HCI Start/Stop**: Click to start or stop HCI logging. Pico ASHA will restart when starting or 
stopping HCI logging. Once stopped, the HCI log file is saved to the file set above

### Log/Messages window (Debug Mode)

The bottom section contains a log window which displays informational, warning and error messages. 
I may ask for this to be copied into an issue if you have difficulties connecting or other issues.

You can right-click inside and `Select All`, then `Copy`.

## Troubleshooting

### Connection/Pairing issues

If you have problems with initial pairing or connecting, please create an [issue](https://github.com/shermp/Pico-ASHA/issues) 
describing the problem. Please copy the contents of the log window into the issue so I have a better 
idea of what the issue might be.

### Choppy/unstable audio

Choppy or unstable audio could be a sign of environmental factors such as interference. There is 
not a lot I can do about this, and some hearing devices may be more susceptible to such issues compared 
to others.

### Stereo sync issues

If the stereo audio starts going out of sync, you can stop and start the audio using the GUI commands.
