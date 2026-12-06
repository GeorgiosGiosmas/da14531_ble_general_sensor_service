# DA14531 BLE Sensor Node

A complete, field-realistic BLE peripheral for the Renesas DA14531. Two I²C sensors
behind custom GATT services, LE Secure Connections pairing with bonds that survive both
reset and firmware updates, dual-bank software update over the air, and a diagnostics
characteristic that still works when the UART is compiled out.

Built on **SDK 6.0.24.1464**, Keil ARMCLANG v6.24. The SDK tree is **unmodified** —
everything here is an overlay in the project directory.

---

## Contents

- [Hardware](#hardware)
- [Build flavours](#build-flavours)
- [Memory map](#memory-map)
- [GATT database](#gatt-database)
- [Sensor capture](#sensor-capture)
- [Security](#security)
- [SUOTA](#suota)
- [Power](#power)
- [Building and flashing](#building-and-flashing)
- [Adapting this for a product](#adapting-this-for-a-product)
- [Known gaps](#known-gaps)

---

## Hardware

| Part | Interface | Notes |
|---|---|---|
| DA14531 (QFN24) | — | Pro Development Kit. DCDC in **Buck mode** at 3.3 V |
| ADXL345 | I²C `0x53` | GY-291 breakout.|
| MCP9808 | I²C `0x1F` | A2/A1/A0 high. HALF resolution (0.0625 °C), 30 ms conversion |
| AT25DF021A / AT25XE021A | SPI | JEDEC `0x1F4301`, 256 KB |

### Pin map

```
P0_0   SPI MOSI   ← also the hardware reset pin; GPIO_Disable_HW_Reset() is mandatory
P0_1   SPI CS                 before any SPI traffic
P0_2   SWCLK      ← debugger, left unused
P0_3   SPI MISO
P0_4   SPI SCK
P0_5   UART2 TX   ← 115200 8N1, debug flavour only
P0_8   I²C SCL
P0_9   I²C SDA    ← remove the LED jumper on the Pro DevKit; it shares this pin
P0_10  SWDIO      ← debugger, left unused
```

`SPOTA_GPIO_MAP = 0x03000104` encodes MISO P0_3 / MOSI P0_0 / CS P0_1 / SCK P0_4 and
must match the table above.

![board-circuit](images/board-circuit.jpg)

---


## Build flavours

One preprocessor symbol, `RELEASE_BUILD`, drives every difference. Every other flag is
*derived* from it rather than set beside it, so the two configurations cannot drift.

| | Debug (symbol absent) | Release (`RELEASE_BUILD`) |
|---|---|---|
| `CFG_PRINTF` / `CFG_PRINTF_UART2` | on | off |
| `CFG_DEVELOPMENT_DEBUG` | on | off |
| `CFG_APP_SECURITY` / `EXCLUDE_DLG_SEC` | off / 1 | **on / 0** |
| `CFG_ENABLE_SMP_SECURE` | off | **on** |
| `CFG_PRF_SUOTAR` / `EXCLUDE_DLG_SUOTAR` | off / 1 | **on / 0** |
| `CFG_WDOG` | off | **on** |
| `USER_CFG_ADDRESS_MODE` | `APP_CFG_ADDR_PUB` | `APP_CFG_CNTL_PRIV_RPA_RAND` |
| Advertised services | DIS | DIS + SUOTA |

**Security and UART logging cannot coexist.** With `CFG_PRINTF` on there are 1800 spare
bytes of RAM; the security stack plus bond database needs more than that. With it off
there are 6432, which is enough. That single measurement is the reason the two flavours
exist and is also why the diagnostics characteristic carries what it
carries.

---

## Memory map

```
            SPI FLASH (256 KB)
0x00000  ┌────────────────────────────┐
         │  secondary bootloader      │
0x04000  ├────────────────────────────┤
         │  image bank 1              │
0x1F000  ├────────────────────────────┤
         │  image bank 2              │  102 400 B available
         │  … ~28 kB used             │   74 192 B free
0x38000  ├────────────────────────────┤
         │  product header            │
0x39000  ├────────────────────────────┤
         │  bond database             │  outlives every firmware update
0x40000  └────────────────────────────┘
```

**A bank cannot overflow into the bond database.** The bank is 102 400 bytes; the whole
of SysRAM is 49 152. The DA14531 has no internal flash and no execute-in-place — the
bootloader copies the image into RAM and the CPU runs from there — so an image large
enough to fill a bank could never be loaded. No build-time check is needed; re-derive
this if you move to a part with more RAM.

### RAM, measured

| | printf on | printf off |
|---|---|---|
| `ER_IROM3` (code + RO) | 27 800 B | 23 424 B |
| Free gap below `RET_DATA` | 1 800 B | 6 432 B |

`RET_DATA` is anchored at `0x07fc8630`. With security enabled it measures 1916 B, up
from 1148 B without — **the security stack costs ~768 bytes of retention.**

---

## GATT database

Three custom services under CUSTS1 (21 attributes), plus Device Information and, in the
release flavour, SUOTA.

| Service | Characteristic | Properties | Format |
|---|---|---|---|
| **1 — Accelerometer** | Control Point | read, write | `uint8`: `0x01` start, `0x00` stop |
| | Data | read, notify | `int16` X/Y/Z little-endian, 6 B, **3.9 mg/LSB** |
| **2 — Temperature** | Control Point | read, write | `uint8`: `0x01` start, `0x00` stop |
| | Data | read, notify | `int16` tenths °C, with a 0x2904 descriptor |
| **3 — Diagnostics** | Data | read | 12 B packed, computed on read |

**Capturing and notifying are separate switches.** The control point says *run the
sensor*; the CCCD says *send me the data*. Disabling notifications does not stop the
capture chain, and enabling them does not start it.

The accelerometer deliberately has **no presentation format descriptor**. 0x2904
describes a single scalar; a three-axis composite would need three of them plus a 0x2905
aggregate — four attributes to describe six bytes, with poor client support and still no
formatted string at the end of it.

### Diagnostics blob

Twelve bytes, naturally aligned, under the 23-byte default ATT MTU so it reads on any
client without negotiation. Built on demand through the read-indirect mechanism rather
than mirrored into the database.

```
byte  0   format_version      current layout is 0x01
byte  1   reset_cause         RESET_STAT_REG, low byte
byte  2   disc_reason         0x13 remote terminated · 0x08 supervision timeout
byte  3   i2c_abort_code      last I²C error (successes are not recorded)
bytes 4-5 i2c_rec_cnt         times the bus-recovery routine ran
bytes 6-7 acc_ccc             accelerometer CCCD, raw
bytes 8-9 tmp_ccc             temperature CCCD, raw
byte 10   last_rssi           int8, dBm
byte 11   i2c_err_cnt         saturating
```

Every I²C call site in both drivers records its abort code here rather than discarding
it. This is the only diagnostic that survives into the release flavour, which is the
argument for putting things in it.

> **Handles are build-dependent.** The release flavour adds the SUOTA service, and
> enabling security adds Central Address Resolution to GAP (+2). Clients must discover
> rather than hardcode.

---

## Sensor capture

Each sensor runs a two-phase chain so the settling time is **slept through, not spun
through**.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Phase1: control point = 0x01
    Phase1 --> Settling: i2c_init, sensor_init,<br/>i2c_release, arm settle timer
    Settling --> Phase2: 20 ms (ADXL) / 40 ms (MCP)
    Phase2 --> Idle: i2c_init, read, deinit,<br/>i2c_release, notify, arm period timer
    Phase2 --> [*]: disconnected
    Idle --> [*]: control point = 0x00
```

Phase 2 **must re-acquire the bus**: `i2c_release()` powers down the DA14531's I²C
controller, not the sensor, so the sensor keeps its configuration across the gap. That is
what makes the split possible, and omitting the re-acquire presents as a hang rather than
an error.

Settle values are 20 ms against the ADXL345's 11.2 ms (τ + 1.1 ms from the datasheet) and
40 ms against the MCP9808's 30 ms at HALF resolution.

**Every stop path powers down the sensor it owns, and only that one.** Cancelling
mid-settle without a power-down leaves the ADXL345 at ~130 µA or the MCP9808 at ~181 µA
until the next reset — silent, and invisible from the UART.

### Power-down is per sensor, and on every stop path

`power_down_adxl345()` and `power_down_mcp9808()` are called from `user_app_init()`, from
`user_app_disconnect()`, and from each control point on disable — each control point
calling only its own.

Cancelling mid-settle without a power-down leaves the ADXL345 at ~130 µA or the MCP9808
at ~181 µA until the next reset: silent, invisible from the UART, persistent. An earlier
single `power_down_sensors()` that shut down both had the opposite failure — disabling
one control point put the *other* sensor into shutdown mid-settle, and phase 2 then read
a retained register and reported the previous conversion.

**An interruptible sequence needs its cleanup on every exit, not just the happy one.**
This pattern appeared five separate times in this project before it was named.

### Temperature conversion

Integer throughout. The register is 13-bit signed in 1/16 °C, so tenths = `raw × 5 / 8`,
exact at HALF resolution:

```c
uint16_t temp_data = reg & 0x1FFF;                       // sign + 12 data bits
int16_t  t = (temp_data & 0x1000) ? (int16_t)(temp_data | 0xE000)
                                  : (int16_t)temp_data;  // sign-extend bit 12
return (int16_t)((t * 5) / 8);                           // 1/16 °C → tenths
```

This replaced a float-and-`sprintf` version that had a real bug: for −1 °C < T < 0 it
computed an integer part of 0, lost the sign, and reported −0.5 °C as `"0.5"`.

### I²C bus recovery

An I²C slave that is interrupted mid-byte holds SDA low indefinitely and has no timeout.
A master reset cannot clear it — only clocking the slave through the rest of its byte
can. `i2c_bus_recovery()` issues up to nine SCL pulses followed by a manual STOP: a
master pretending to finish a transaction it never started.

It runs at boot and on every wake. Measured at roughly **0.1 µA** of the budget, which
buys a useful property: the bus is known-good after every wake regardless of what
happened before sleep, so no invariant about sleep entry has to be maintained.

A separate bounded wait, `i2c_wait_idle()` — 20 polls × 100 µs, a 2 ms ceiling against a
longest legitimate transaction of ~200 µs — runs before every `i2c_release()`. Releasing
the controller while a STOP is still shifting out can freeze the pads with SDA low. On
the normal path this costs one register read.

---

## Security

LE Secure Connections, Just Works, bonded — **Mode 1, Level 2**.

```
GAP_AUTH_BOND | GAP_AUTH_SEC      LESC with bonding
GAP_SEC1_NOAUTH_PAIR_ENC          unauthenticated pairing with encryption
GAP_IO_CAP_NO_INPUT_NO_OUTPUT     no display, no keyboard
LTK + IRK + CSRK distributed both directions
```

LESC and Just Works are **orthogonal axes**. LESC gives ECDH protection against passive
eavesdropping; Just Works gives no MITM protection. Levels 3 and 4 are unreachable with
`NO_INPUT_NO_OUTPUT` whatever else is configured.

### Enforcement is per attribute

The profile-wide gate is open (`APP_CUSTS1_SEC_REQ = SRV_PERM_ENABLE`) and security sits
on individual attributes:

- **Both control points** require an encrypted link. Since nothing produces data until a
  control point is written, this gates the whole sensor path.
- **The data characteristics** require an encrypted link to read.
- **The CCCDs stay open.** An unpaired peer can subscribe, but nothing notifies until a
  control point is written. *This invariant is held by convention, not by permission
  bits — if anything ever starts notifying autonomously, the CCCDs become a leak.*
- **Diagnostics stay fully open**, deliberately. You read them when things are broken,
  and sometimes bonding is what is broken.

**SUOTA needs its own gate.** `app_set_prf_srv_perm(TASK_ID_CUSTS1, …)` covers CUSTS1
only; `TASK_ID_SUOTAR` is a separate profile and without
`app_set_prf_srv_perm(TASK_ID_SUOTAR, APP_SUOTA_SEC_REQ)` an unpaired peer can push
firmware.

Pairing is triggered by the ATT insufficient-authentication error on discovery, not by a
Security Request. That matters here: on the DA14531 the ROM patch that arms the SMP
timeout on a transmitted Security Request is **not available**, so a peer that ignores
one leaves SMP parked.

### Privacy

Controller privacy, network mode, RPA rotating every **150 s** (the SDK minimum).
Resolution happens in the link layer, so the host is not woken to resolve every
advertisement — which matters on a part where the whole power argument is about not
waking up.

Verified over 15 minutes with a reconnect every 180 s: five reconnects, every one to a
freshly rotated address, all five resolved from the stored IRK with the bond intact.

### Bonds

Stored in SPI flash at `0x39000`, outside both image banks. They survive reset **and
firmware updates** — which is correct behaviour for a product, and the reason the
database lives where it does.

Note that bonds survive updates partly because the IRK is compiled into the image and is
identical in every build. If you implement a per-device IRK, it must be **loaded from
persistent storage, never regenerated**, or the first update breaks every bonded peer.

---

## SUOTA

Dual-bank with a secondary bootloader. The bootloader discards any bank whose validflag
or CRC fails and boots the highest version among what remains.

```mermaid
sequenceDiagram
    participant C as SUOTA app
    participant D as DA14531
    C->>D: enable status notifications
    C->>D: SPOTA_MEM_DEV = 0x13000001
    D-->>C: status: image started
    C->>D: SPOTA_GPIO_MAP = 0x03000104
    C->>D: SPOTA_PATCH_LEN = 244
    loop 116 blocks
        C->>D: SPOTA_PATCH_DATA
        D-->>C: status: block OK
    end
    C->>D: SPOTA_MEM_DEV = end
    D->>D: write image header, reboot
```

### The version string has rules

`mkimage` reads the version header **as text**, grepping for the literal tokens
`SDK_VERSION` and `SDK_VERSION_DATE`. Rename the macros and the image header's version
field comes out empty, with no error anywhere.

The version needs **four numeric components**. Three (`0.0.8`) is rejected by the Android
SUOTA app with *Invalid image version string format* before the first block lands. A
leading `v_` is stripped by `mkimage` so it never reaches the header — but it does reach
Device Information, so keep it for convention.

```c
#define SDK_VERSION         "v_0.0.0.10"
#define SDK_VERSION_DATE    "2025-08-12 12:55 "
#define SDK_VERSION_STATUS  "REPOSITORY VERSION v_0.0.0.10"
```

Comparison is numeric per component, not lexicographic: `v_0.0.0.10` correctly beats
`v_0.0.0.9`.

**Every test image needs a fresh version.** The device compares an incoming image against
*both* banks and refuses one it already holds. The refusal presents as a transfer dying
at varying points across builds, which looks like a transport problem and is not.

### Connection parameters are the central's job

The firmware makes **no** connection-parameter request during an update. The Android
SUOTA app negotiates a fast link itself before writing the memory device — 15 ms,
latency 0 — and the central has unilateral authority to impose it.

### Measured

28 269 B in 116 blocks of 244 takes **about 4 seconds**:

- the first ~10 blocks go at the pre-existing 250 ms interval — one block per connection
  event, ~2.5 s;
- the central's connection update reaches its instant and the link moves to 15 ms;
- the remaining ~106 blocks land in about 2 s.

Most of the transfer time is waiting for the instant, not moving data. Do not judge
throughput from a run that ends before the instant arrives.

### Tested

| Case | Result |
|---|---|
| Clean update → reboot → new image runs | pass |
| Power cut mid-transfer | pass — still boots the old image |
| Anti-rollback: older version offered | pass — refused against both banks |
| Update targeting either bank | pass |
| Full transfer with the watchdog enabled | pass |
| Link drop mid-transfer | pass — times out, device recovers, reconnects |

---

## Power

| | µA |
|---|---|
| ADXL345 breakout, on-board LDO quiescent | 83 |
| UART / `CFG_PRINTF` | ~15 |
| DA14531 extended sleep | ~1 (For some reason it is increased)!|
| MCP9808 (shutdown) | ~0 |
| **Advertising, sensors powered down** | **99** |
| Connected, both chains + 1 Hz RSSI (average)| 137 |

### Advertising
![advertising](images/advertising.png)

### Connected - Both measuring
![connected-measuring](images/connected-measuring.png)


---

## Building and flashing

1. Open the project in Keil µVision and select the DA14531 target.
2. **Options for Target → C/C++ → Preprocessor Symbols**: add `RELEASE_BUILD` for the
   production flavour, or leave it out for the debug flavour with UART logging.
3. Build.
4. Run `mkimage` against the output `.bin` and `sdk/platform/include/sdk_version.h` to
   produce a headered `.img`.
5. Build the multi-image binary from the bootloader, both `.img` files and the product
   header, at the offsets in the memory map above.
6. Program with SmartSnippets Toolbox over SPI.

For subsequent updates, use the SUOTA app on Android with a `.img` carrying a **higher**
four-component version than either bank.

---

## Adapting this for a product

| Where | What | Why it matters |
|---|---|---|
| `user_config.h` → `.irk` | SDK example `00 01 02 … 0f` | Identical on every unit, so RPA privacy is defeated by anyone with the binary. Generate per device and persist it — see the note under Bonds |
| `da14531_config_advanced.h` → `CFG_NVDS_TAG_BD_ADDRESS` | SDK default | Needs an address from your own OUI |
| `user_profiles_config.h` | DIS strings, PnP ID | Renesas / Dialog placeholders |
| `user_config.h` → `USER_DEVICE_NAME` | `DA14531-SENSOR-n` | |
| `user_custs1_def.h` | 128-bit service UUIDs | Generate your own |

---

## Known gaps

Deliberate, and written down rather than hidden.

**Service Changed is not persisted.** SDK6 has no `default_app_on_svc_changed_cfg_ind`,
and adding one means extending the bond record format. A bonded client that cached
handles before an update may use stale ones. Mitigated by clients discovering rather than
hardcoding, which they should do anyway.

**The bond database has no schema version.** If a future firmware changes the stored
layout it reads the old format as garbage. The right fix is a magic word checked by the
*new* image at first boot — not an erase issued by the outgoing one, which would run
before a reboot that might never happen.

**The drivers include application headers**, so `ADXL345.c` and `MCP9808.c` are not
drop-in reusable. They started from the SDK's own example drivers and kept that shape.
The cleaner form returns status codes and passes data by reference.

**SPI flash acquisition happens in four places** with slightly different preambles. One
acquire/release pair owning the reset pin, the environment, initialisation and power-down
would retire a whole class of bug.

**Heap sizes clear the linker rather than reflect a measurement** with security and SUOTA
both on. Measuring requires `CFG_USE_HEAP_LOG`, which requires `CFG_DEVELOPMENT_DEBUG`,
which costs 2264 bytes the release build does not have.

**Service 3's UUID has a one-nibble typo** — byte 7 is `0x8` where the other two services
have `0x8f`. Valid, inconsistent, and now effectively frozen because bonds exist.

**Diagnostics are readable without pairing.** A deliberate trade, listed so that it reads
as a decision.
