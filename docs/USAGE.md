# Usage and firmware updates

The [user manual (PDF)](DRAMscope-Cartridge-Manual.pdf) covers every screen, colour and sound,
and what to do when the cartridge finds a fault. This page is the short version.

## Using it

1. Switch the C64 **off**.
2. Unplug any joystick from port 1: it shares the keyboard's wiring.
3. Plug the cartridge into the expansion port, label side up.
4. Switch the C64 on. The start screen shows this C64's +5 V, SID, CIA and ROM checks and the
   last saved test. Choose your board, or wait: the countdown ends and testing starts by itself.
5. Leave it running. It counts the runs until you reset or switch off.

On the start screen, **K** opens the keyboard and joystick test and **Q** shows the last saved
result as a QR code for your phone. The reset button on the end of the cartridge resets the C64
at any time; the saved record is kept.

<div align="center">
  <img src="img/healthy.png" alt="The test screen of a healthy C64" width="400">
  <img src="img/fault.png" alt="The test screen with a fault found" width="400">
</div>

## Updating the firmware

With the cartridge **out of the C64** (switch the C64 off first):

1. Connect it to a computer with a USB cable. After a moment a drive called **RP2350** appears.
2. Copy [`firmware/dramscope_cart.uf2`](../firmware/dramscope_cart.uf2) onto it. The drive
   disappears, then comes back when the update has taken.
3. Unplug the cable.

No button is needed: the firmware goes into update mode by itself when it sees USB.

If the RP2350 drive does not appear (after a failed update, say): unplug the cable, push a
straightened paperclip gently into the small hole in the top of the case, just past the label
towards the USB end, and hold it down while you plug the cable back in. That presses the Pico's
BOOTSEL button. Let go when the drive appears, then copy the file as above.

**Never connect USB while the cartridge is in the C64.** If it is connected there, the cartridge
makes itself safe and does nothing.
