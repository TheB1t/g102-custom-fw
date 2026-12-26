# "1855" optical sensor

The chip in the G102 LIGHTSYNC is marked `1855 Rev 007`. There is no public
datasheet. Everything here comes from a logic analyzer capture of the stock
firmware and from experiments on a real mouse.

Each fact has a source:

- **capture**: visible in [digital.csv](../captures/digital.csv), the SPI traffic of
  the stock firmware. This is the main source.
- **mouse**: works in this firmware on a real mouse
- **early**: early tests, mostly with bit-banged SPI on a Raspberry Pi. That setup
  was unreliable, so recheck these before you rely on them.
- **guess**: not proven

If two sources disagree, trust the capture. It has one gap: the mouse did not move,
so it says nothing about motion data.

## SPI

Mode 3, 8 bits, MSB first. Every transaction starts with CS low and ends with CS
high, there is no other framing.

MISO floats while CS is high. If you forget CS, you can read a shifted echo of
MOSI that looks like a real answer (early).

Timing of the stock firmware (capture):

| What | Value |
| --- | --- |
| SCK | about 6 MHz |
| byte to byte | about 2.4 us |
| CS low to first clock | 0.6-0.8 us |
| last clock to CS high | about 0.6 us |
| motion read | every 1 ms |

Early tests lost bits above about 2 MHz. The capture shows that the sensor itself is
fine at 6 MHz, so that was most likely the Raspberry Pi setup.

## Registers

![Register access](images/spi_register.svg)

Bit 7 of the address selects read. The answer comes one byte later, so reads can
be chained: send the next address while the previous value arrives.

A write also returns something: the old value of the register arrives together with
the new one (capture). For example, `20 07 24 07` returns `1F` for both registers,
the value written during init. This is a cheap way to check that a write worked.

Known registers:

| Address | What | Source |
| --- | --- | --- |
| `0x00` | motion status, bit 7 = motion data is valid | mouse |
| `0x02` | `0x80` ends the init sequence, probably "apply" | capture, guess |
| `0x05`, `0x06` | low 8 bits of dx, dy | mouse |
| `0x07` | high 4 bits of dx and dy | mouse |
| `0x0A` | reads `0xAA`, handy as an "is it alive" check | capture |
| `0x0A` | writing `0x48` probably resets the sensor, see Init sequence | capture, guess |
| `0x20`, `0x24` | DPI / 50 - 1 for X (forward/back) and Y (left/right), which is which is not proven | capture, guess |
| `0x2A`-`0x2F` | access to internal memory, see below | capture |
| `0x30`-`0x36` | trim values, see below | capture |
| `0x40`, `0x43`, `0x4A`, `0x4B`, `0x76` | reading of trim words, see below | capture |
| `0x3B`, `0x3C` | change while the mouse moves, maybe surface quality or shutter | early, guess |

Tried and did not work (early):

- Reading `0x07` and `0x08` one by one always gives 0. Use the motion read below.
- `0x58` is not a frame grabber like in PMW3360/3389. After writing `83` to
  `0x12`, 1024 reads of `0x58` returned only zeros.

All registers after the stock init, before the DPI write (early). The stock init
writes 26 of these registers, not counting `0x0A` and the ones used to access memory
and trim. All 26 values match the capture, so the dump looks good:

```
       +0  +1  +2  +3  +4  +5  +6  +7  +8  +9  +A  +B  +C  +D  +E  +F
 0x00: 92  01  80  00  03  00  00  00  00  60  AA  40  06  06  11  02
 0x10: 0C  08  00  32  06  03  30  0B  00  00  00  00  00  00  00  20
 0x20: 1F  FA  C8  97  1F  0D  F2  76  A0  80  00  00  00  F1  F0  00
 0x30: 16  40  0A  0A  12  0B  88  00  FF  FF  FF  FF  11  10  0A  A1
 0x40: 00  00  00  00  00  00  01  01  02  00  3B  CC  00  00  00  00
 0x50: 00  00  00  00  00  00  00  00  00  00  00  00  00  40  03  02
 0x60: 14  09  00  0A  06  03  20  00  00  00  00  00  00  00  00  00
 0x70: 00  03  FF  00  00  00  00  00  00  00  00  10  00  00  00  00
```

## Motion and DPI

![Motion read and DPI write](images/spi_burst.svg)

The motion read is four chained reads: `0x00`, `0x05`, `0x06`, `0x07`. dx and dy
are signed 12-bit. In `dxyH` the upper 4 bits belong to dx and the lower 4 bits
to dy (mouse). With the opposite order the cursor jumps.

If bit 7 of the status is 0, ignore the rest. Bit 7 does not mean "the mouse
moved": the status is `0x92` at rest, with zero motion (capture), and `0x83` while
moving (early).

The stock firmware sets DPI with one 4-byte transaction, `20 07 24 07`, and sends
nothing after it (capture). In early tests two separate transactions for `0x20` and
`0x24` changed only X, so this firmware also rewrites `0x21`-`0x23` and sends
`02 80`. That works, but is probably not needed.

DPI is (value + 1) * 50, like in Logitech HERO (guess). The init value `0x1F` is then
1600, and `0x07` is 400, the default of the stock firmware on this mouse. The maximum of
8000 is `0x9F`. This firmware starts with 400.

## Init sequence

The sensor needs about 100 ms of stable power before the first transaction
(early). Then the stock firmware does this (capture):

```mermaid
sequenceDiagram
    participant M as MCU
    participant S as Sensor
    M->>S: 02 08 (first pass only)
    Note over M,S: 407 ms
    loop two passes, 166 ms apart
        M->>S: 0A 48
        M->>S: upload patch, 520 words
        S-->>M: read it back, 520 words
        S-->>M: read trim, 9 words
        M->>S: write trim to 0x30-0x36
        M->>S: 09 60, config block, 02 80
    end
    M->>S: 20 07 24 07 (DPI)
    loop every 1 ms
        S-->>M: motion read
    end
```

`0A 48` looks like a reset. The first pass changes the config registers, but in the
second pass their old values are the same as before the first one (capture).

With only one pass the sensor returned a status but no motion (early). The reason is
unknown.

The config block is one transaction:

```
0B 40  0C 06  0D 06  0E 11  20 1F  21 FA  22 C8  23 97  24 1F
25 0D  26 F2  27 76  28 A0  29 80  3D 10  1F 20  61 09
```

### Trim

The stock firmware reads nine 16-bit words from the sensor. It sends `76 92`,
then for each word `40 <n>`, `43 01`, `43 00`, `CA CB 80`, and at the end
`76 00` (capture). `CA CB 80` is a normal chained read of `0x4A` and `0x4B`. My
mouse returned:

| n | value | | n | value | | n | value |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `80` | `D7 D7` | | `83` | `16 40` | | `86` | `88 00` |
| `81` | `FF FF` | | `84` | `0A 0A` | | `87` | `2E 3F` |
| `82` | `00 5A` | | `85` | `12 0B` | | `88` | `3B CC` |

Then it writes the first 7 bytes of words `83`-`86` to registers `0x30`-`0x36`.
Before that the registers hold `18 40 08 08 10 0B 88`, close to the new
`16 40 0A 0A 12 0B 88` (capture). So this is probably factory calibration, different
for each sensor (guess). One mouse is not enough to check.

### Patch

The two big transactions in `sensor_frames.h` are not config tables. `FRAME2`
uploads code into the sensor, `FRAME3` reads it back to check it (capture).

Memory access: `2A CF` opens it, `2B` sets the mode, `2C` and `2D` set the word
address (high, low), `2E` and `2F` carry the two bytes of a word, a single `80`
ends a block, `2A 00` closes it.

| Address | Words | Mode | What |
| --- | --- | --- | --- |
| `0x0A00` | 511 | `06` | 256 words of code, filler `E0 F0`, last word `03 02` |
| `0x0DE4` | 8 | `06` | `0A00 0000 0000 0AE6 0A13 0000 0000 0000` |
| `0x00F0` | 1 | `05` | `0A00` |

What it looks like (guess):

- Instructions are 16-bit. The core is unknown.
- `E0 F0` is probably a NOP: besides the filler it also appears three times inside
  the code.
- `0x0DE4` is a table of hooks. `0x0A00`, `0x0A13` and `0x0AE6` are three entry
  points in the patch.
- `F8 pp` followed by `80 ll` is a call or jump to address `ppll`. All 38 of them
  go below `0x0A00`, probably into the sensor's ROM.
- The patch lives in RAM, because it is uploaded at every start.

`srom_verified_1020.bin` is this upload without its first word, `62 80`.

## Where this firmware differs from stock

| What | Stock (capture) | This firmware |
| --- | --- | --- |
| SCK | about 6 MHz | 1.5 MHz |
| pauses around CS | 0.6-0.8 us | much longer, not measured |
| `02 08` | once, then a 407 ms pause | in both passes, no pause |
| trim | read from the sensor | constants from one mouse |
| patch readback | read back after upload | read back, result ignored |
| DPI | `20 07 24 07` | 10 bytes, then `02 80` |

The firmware works, but every row is a place to move closer to stock.

## Open questions

- What the three hooks change. Try to disable them one by one.
- Does the sensor work without the patch?
- Is the trim really different on another mouse?
- Which of `0x20` and `0x24` is which axis of the mouse.
- Lift-off distance, sleep modes, LED current. `0x15` (`0x32` after init) may be a
  sleep timer.
- Where the sensor comes from. Mouse databases call it "PixArt 1855" without
  proof. The protocol looks similar to Logitech HERO, see
  [hero-re](https://github.com/you-wouldnt-reverse-engineer-a-rat/hero-re) (guess).

Be careful with writes to unknown registers, they may damage the sensor.

## Tools

- [sensor_1855_dasm.py](../captures/sensor_1855_dasm.py) decodes a Saleae CSV into
  transactions. Its output for the capture is
  [digital.dasm](../captures/digital.dasm).
- The register dump was made with a bit-banged SPI on a Raspberry Pi Zero W.
