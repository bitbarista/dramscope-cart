# Known issues and limits

- **Bus timing is proven on the bench, not in simulation.** The board-level simulator has no time
  inside a clock cycle, so the Pico's timing on the bus rests on the cartridge running in a real
  C64.
- **The time-of-day clocks are not tested in simulation.** The simulator's CIA has no TOD clock.
  On hardware the cartridge reads TOD as OK on a healthy C64 (see the photo in the
  [README](../README.md#tested)).
- **The +5 V reading is good to roughly ±0.15 V.** The screen shows it to one decimal place.
- **USB is for firmware updates only,** with the cartridge out of the C64. If USB is connected
  while it is in the C64, the cartridge makes itself safe and does nothing.
- **Check the placement preview.** Not every CPL angle in the JLCPCB order files has been seen in
  JLCPCB's preview. Check every polarised part before paying
  ([ordering](../hardware/jlcpcb-revb/ORDERING.md)).
