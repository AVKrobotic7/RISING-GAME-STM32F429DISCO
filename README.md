# 🏎️🚀 RASING GAME V1.1 — Embedded Multi-Stage Arcade & Space Game for STM32F429disco

**Author:** AVKROBOTICS  
**Location:** Kyiv, Ukraine (2026)  
**Platform:** STMicroelectronics **STM32F429xx** (ARM Cortex-M4F @ 160 MHz, FreeRTOS, SPI5 TFT LCD 320×240, SDIO/FatFs, DAC Procedural Audio)
BOARD MB1075B
---

## 📖 Overview

**RASING GAME V1.1** is a real-time embedded two-stage arcade game written in C for the **STM32F429** microcontroller without external graphics accelerators with audio decoder chips DAC I2S UDA1334A

1. **Stage I — Highway & Formula Racing:**
   * Multi-lane dynamic road scrolling with customizable sky/horizon colors and difficulty parameters loaded from a **FAT32 SD card**.
   * AI rival vehicles, pit-stop garage animations (`garaj.h`) with a mechanic replacing detached wheels, and interactive roadside events (windstorms, falling trees cleared by a chainsaw-wielding lumberjack, fuel barrels, and engine fires).
2. **Stage II — Spaceport & 7-Sector Deep-Space Odyssey:**
   * Interactive launchpad hangar to select one of 7 spacecraft (`ship1`–`ship7`) before liftoff.
   * **Sector 1 (Launch & Ascent):** Earth backdrop, checkerboard cloud/fog ascent (`oblako1` + `tuman1`), 60 twinkling stars, and 10 diagonal meteors.
   * **Sectors 2, 3, 5 (Orbital Combat):** Battles around Jupiter, Saturn, and a Spiral Galaxy against heavy UFOs (`ufo_rival`) followed by agile alien fighter waves (`alien1`–`alien4`) with allied escorts and mid-flight astronaut repairs.
   * **Sector 4 (Black Hole):** Gravitational vortex sequence pulling ships and debris inward before the player breaks free.
   * **Sector 6 (Space Station Defense):** Orbital station (`space_station2`), alien fighter waves, and horizontal allied cruisers (`union1`, `union2`).
   * **Sector 7 (Lunar Arrival & Credits):** Approach to the Moon (`luna`) surrounded by 100 twinkling cross stars, victory fanfare, and a final credits screen featuring a **240×80 panorama of Kyiv Pechersk Lavra** before automatic system reset.

---

## 🛠️ Hardware Specifications

| Component | Interface / Pinout | Technical Details |
| :--- | :--- | :--- |
| **Microcontroller** | **STM32F429xx** | ARM Cortex-M4F @ **160 MHz**, 2048 KB Flash, 256 KB SRAM |
| **Display** | **SPI5** (`PF7` SCK, `PF9` MOSI) + GPIO (`CS`, `DC`, `RST`) | **320×240 TFT LCD** in **RGB565** (16-bit color) with dirty-rectangle rendering |
| **Storage** | **SDIO / SPI** + **FatFs** | Reads level parameters (`g_level_cfg`) from a microSD card at boot |
| **Audio** | **DAC / TIM + DMA** | Real-time procedural 15-effect sound synthesizer (no MP3/WAV IC required) |
| **Controls** | **GPIOA** (`PA1`, `PA2`, `PA0`blue menu button on board) | Active-low tactile buttons with internal pull-ups (`GPIO_PULLUP`) |


## 📸 Schematic & Assembled Hardware Preview
| assembled board,  STM32F429 DISCO display, external buttons, and SD, with audio decoder chips DAC I2S UDA1334 | 
| :---: |
| ![Hardware Setup](docs/board.jpg) | 

| Display 1: Select CAR | Display 2: FINISH |  Display 4: falling trees | 
| :---: | :---: | :---: |
| ![Screen 1](docs/select_car.jpg) |![ Screen 2](docs/display_start.jpg) | ![ Screen 3](docs/display_1.jpg) |

| Display 5: Winners' podium | Display 6: Spaceport |  Display 7: The start of the space race | 
| :---: | :---: | :---: |
| ![Screen 5](docs/display_2.jpg) |![ Screen 6](docs/display_3.jpg) | ![ Screen 7](docs/display_4.jpg) |

| Display 8: RECORD | Display 9: black hole |  Display 10: END | 
| :---: | :---: | :---: |
| ![Screen 8](docs/display_5.jpg) |![ Screen 9](docs/display_6.jpg) | ![ Screen 10](docs/display_end.jpg) |



### microSD Card Module Wiring (`SPI4` on STM32F429I-DISC1 / MB1075B)

| microSD Module Pin | STM32F429 (MB1075B) Pin | Functional Description |
| :--- | :--- | :--- |
| **VCC / 3.3V** | `3V3` | 3.3 V power supply for the SD card |
| **GND** | `GND` | Common ground |
| **SCK / CLK** | `PE2` (`SPI4_SCK`) | SPI serial clock signal |
| **MISO / DO** | `PE5` (`SPI4_MISO`) | Data output from SD card to STM32 |
| **MOSI / DI** | `PE6` (`SPI4_MOSI`) | Data input from STM32 to SD card |
| **CS / SS** | `PE4` (`GPIO_Output`) | SD card Chip Select (active-low) |

---

## 🎮 Controls

| Button / Pin | Menu & Spaceport Hangar | Stage I: Highway Racing | Stage II: Deep-Space Flight |
| :--- | :--- | :--- | :--- |
| **`PA0` (START)** | Select CAR/spacecraft | Steer **Up** (upper lanes) |
| **`PA1` (Left / Up)** | Navigate options / Select spacecraft | Steer **Up** (upper lanes) | Fly **Left** (`-X`) |
| **`PA2` (Right / Down)** | Navigate options / Confirm selection | Steer **Down** (lower lanes) | Fly **Right** (`+X`) |
| **Auto-Fire / Physics** | Automatic preview & audio feedback | Automatic acceleration & collision events | Automatic laser fire & escort support |


### Audio Output (`DAC UDA1334A` / `TIM` Procedural Sound Synthesizer)

| Audio Signal | STM32F429 (MB1075B) Pin | Mode / Peripheral | Functional Description |

| I2S2_WS| `PB12`  | VERY HIGH
| I2S2_CK| `PB13`  | VERY HIGH
| I2S2_SD| `PC3`  | VERY HIGH

Analog waveform output to external amplifier / speaker (`sound_fx.c`) |
| **GND** | `GND` | Ground | Common audio ground reference |

---

## 📂 Project File Structure

```text
Projekt27/
├── Core/
│   ├── Inc/
│   │   ├── main.h                  # MCU pin definitions and HAL initialization headers
│   │   ├── race_common.h           # Shared screen constants (320x240), structs, and globals
│   │   ├── sd_menu.h               # SD card configuration structure (g_level_cfg) & menu API
│   │   ├── space_game.h            # 7-sector space campaign public interface
│   │   ├── sound_fx.h              # SoundEffect_t enum (15 procedural audio effects)
│   │   ├── garaj.h                 # Roadside pit-stop garage sprite (60x50 RGB565)
│   │   ├── ship1.h .. ship7.h      # 7 selectable player spacecraft sprites
│   │   ├── alien1.h .. alien4.h    # Agile alien fighter sprites
│   │   ├── union1.h, union2.h      # Horizontal allied cruiser sprites
│   │   ├── space_station2.h        # Orbital space station sprite (90x95)
│   │   ├── eart.h, upiter.h, saturn.h, luna.h, black_hole.h, spiral_galactik.h
│   │   ├── oblako1.h, tuman1.h, star.h, astro_repair.h, ufo_rival*.h
│   │   └── lavra1.h                # Kyiv Pechersk Lavra panorama (240x80 RGB565)
│   │
│   └── Src/
│       ├── main.c                  # Clock setup (160 MHz), peripheral init, RTOS startup
│       ├── freertos.c              # FreeRTOS task management
│       ├── sd_menu.c               # FatFs SD card parser & pilot/vehicle selection menu
│       ├── racing_game.c           # Stage I main loop, scoring, and sector progression
│       ├── race_road.c             # Dynamic road scrolling, sky colors, trees, and grass
│       ├── race_objects.c          # Cars, AI rivals, wheels, mechanics, and explosions
│       ├── race_collisions.c       # Pit-stop garage wheel repair & fallen tree chainsaw scenes
│       ├── spaceport_scene.c       # Spacecraft hangar selection & launch sequence
│       ├── space_game.c            # Stage II 7-sector state machine, combat & credits screen
│       └── sound_fx.c              # Procedural waveform generator for all 15 sound effects
│
├── FATFS/                          # FatFs middleware & SDIO/SPI disk I/O driver
├── Middlewares/Third_Party/FreeRTOS/ # CMSIS-RTOS v2 kernel
└── README.md                       # Project documentation
```

---


## 💾 SD-Card Configuration (`g_level_cfg`)

Place up to four level configuration files in the root directory of a **FAT32-formatted** microSD card to customize sector environments, race duration, traffic density, and space combat difficulty without recompiling the firmware (built-in defaults are used automatically if no SD card is inserted):

* **Supported Configuration Files:**
  * `rasing1.txt` — Level 1 preset
  * `rasing2.txt` — Level 2 preset
  * `rasing3.txt` — Level 3 preset
  * `rasing4.txt` — Level 4 preset

### Example Configuration File (`rasing1.txt`)

```ini
RACE_TIME=92
SECTOR1_COLOR=0xFFE0
SECTOR2_COLOR=0xFFE0
SECTOR3_COLOR=0xFFE0
SECTOR4_COLOR=0xFFE0
CAR_SPEED=4
BARREL_FREQ=45
RIVAL_FREQ=70
SPACE_SECTORS=6
SPACE_ENEMY_SPEED=4
SPACE_ALLY_COUNT=2
```


### Parameter Definitions

| Parameter | Default | Valid Range | Functional Impact in Gameplay |
| :--- | :---: | :---: | :--- |
| `RACE_TIME` | `92` | `15 .. 250` (sec) | Race duration in seconds for each of the 3 championship participants. Do not exceed `255`, as the countdown timer variable `sec_left` is stored as `uint8_t`. |
| `SECTOR1_COLOR` | `0x528A` | `0x0001 .. 0xFFFE` | Roadside background color behind the foliage at distance `0 – 999` (**Sector 1: City**). A value of `0x0000` is treated as "unset" and falls back to the built-in default color. |
| `SECTOR2_COLOR` | `0xFD20` | `0x0001 .. 0xFFFE` | Roadside background color at distance `1000 – 1999` (**Sector 2: Desert**). |
| `SECTOR3_COLOR` | `0x041F` | `0x0001 .. 0xFFFE` | Roadside background color at distance `2000 – 2999` (**Sector 3: Sea**). |
| `SECTOR4_COLOR` | `0x2589` | `0x0001 .. 0xFFFE` | Roadside background color at distance `3000+` (**Sector 4: Forest**). |
| `CAR_SPEED` | `4` | `2 .. 9` | Player car speed and overall game pacing:<br>• `2..3` — Slow training pace (road marking step `1`, distance `+1`);<br>• `4..5` — Standard speed (road marking step `2`, distance `+1`);<br>• `6..9` — Turbo mode (road marking step `3`, distance `+2`, accelerated stream of barrels and rivals).<br>*Values above `10` are not recommended to prevent the car from "tunneling" past thin obstacles between frames.* |
| `BARREL_FREQ` | `45` | `10 .. 200` (px) | Maximum random distance spread (`rand() % BARREL_FREQ`) before the next fuel barrel spawns after the previous one leaves the screen:<br>• `10..25` — Dense, near-continuous stream of barrels;<br>• `45` — Standard spawn interval;<br>• `100..200` — Sparse barrels, relaxed track. |
| `RIVAL_FREQ` | `70` | `15 .. 220` (px) | Maximum random delay (`rand() % RIVAL_FREQ`) before the next overtaking AI rival car enters from behind:<br>• `15..30` — Heavy rival traffic;<br>• `70` — Standard traffic density;<br>• `120..220` — Infrequent overtakes. |
| `SPACE_SECTORS` | `6` | `1 .. 6` | Number of active SD-configured space sectors (followed by Sector 7 Lunar Arrival). |
| `SPACE_ENEMY_SPEED` | `4` | `2 .. 8` | Horizontal patrol speed of enemy UFOs and agile alien waves (`alien1`–`alien4`). |
| `SPACE_ALLY_COUNT` | `2` | `0 .. 2` | Number of vertical allied escort ships (`0`–`2`) supporting the player in space combat sectors. |


### `RGB565` Color Palette Reference for Sector Backgrounds

| `RGB565` Code | Visual Color | Suggested Theme / Location |
| :---: | :--- | :--- |
| `0x0008` | Dark Blue (Night Sky) | Night City / Midnight Highway |
| `0x0015` | Deep Blue (Ocean) | Sea Coast / Night Bay |
| `0x041F` | Bright Sky Blue | Sunny Beach / Coastal Highway |
| `0x07FF` | Cyan / Ice Blue | Arctic / Frozen Ice Track |
| `0xFFFF` | Snow White | Winter Snowy Track |
| `0x2589` | Rich Green | Forest / Summer Meadows |
| `0x0200` | Dark Green | Night Forest / Jungle |
| `0xFD20` | Sandy Orange | Desert / Sahara |
| `0xFFE0` | Bright Yellow | Sand Dunes / Sunny Steppe |
| `0x8000` | Dark Maroon | Volcanic Wasteland / Mars |
| `0x528A` | Asphalt Gray / Concrete | Urban Cityscape / Industrial Zone |
| `0x4008` | Dark Purple | Dusk / Neon Metropolis |


## 🔧 Build & Flash Instructions

1. Open the project in **STM32CubeIDE** (or build via `arm-none-eabi-gcc`).
2. Ensure **Hard-Float ABI** (`-mfpu=fpv4-sp-d16 -mfloat-abi=hard`) is enabled.
3. Build the target (`Ctrl+B`) — firmware footprint is approximately **~620 KB Flash** and **~32 KB SRAM**.
4. Flash the resulting `.elf` / `.bin` image onto your **STM32F429** board via **ST-LINK**.

---
## 📸Excerpts from 10 variations of game scenarios.

| Players Scenario | 
| :---: |
| ![Hardware1](docs/scenario_gameV1_1.jpg) | 

| Sound effects script | 
| :---: |
| ![Hardware2](docs/scenario_soundV1_1.jpg) | 

|Game Topology Version 0.1 | 
| :---: |
| ![Hardware3](docs/topology.jpg) | 

| Hardware-software architecture |
| :---: |
| ![Hardware4](docs/scenario_STM32.jpg) | 

| Ship sprite | 
| :---: |
| ![Hardware5](docs/Shipsprite.jpg) | 

| Spaceport sprites|
| :---: |
| ![Hardware6](docs/Spaceportsprites.jpg) | 

| Enemy sprite |
| :---: |
| ![Hardware7](docs/Enemysprite.jpg) | 
---
## 💾 SD-Card Configuration

I'm working on a project on STM32F429 discovery board, because of the small size of the internal flash I have used SD card module with SPI communication standard to store the images

For the STM32F429 Discovery board, I have developed functional code to read data from an SD card via the SPI4 interface.
The failure encountered while working with the SD card was not due to a single bug, but rather a chain of five architectural and software-related mismatches between FatFs, FreeRTOS, the HAL SPI4 driver, and the hardware protocol for microSD initialization.
Each of these five issues is analyzed in detail below—this serves as a practical guide that will enable you to write or port a low-level `user_diskio.c` driver for any STM32 project on your own.

1. Conflict between multithreading and volume mounting (`f_mount` + `_FS_REENTRANT` in FreeRTOS)
• What happened: Calling `f_mount(&sd_fs, "0:", 1)` (with the `opt` parameter set to 1, for immediate mounting) from within a FreeRTOS task—while the `_FS_REENTRANT = 1` option was enabled in `ffconf.h`—caused the system to hang before even entering the disk driver.
• Why this occurs: When `_FS_REENTRANT = 1`, every FatFs function calls `ff_req_grant()` to attempt to acquire an OS mutex/semaphore. In the context of CMSIS-RTOS v2 on STM32, if this call is made early from within a task, the synchronization object may not yet be ready, or it may trigger a deadlock.
• Rules for `diskio.c` and application code:
	• If only one FreeRTOS task accesses the SD card, set `#define _FS_REENTRANT 0` in `ffconf.h`.
	• Use deferred mounting—`f_mount(&sd_fs, USERPath, 0)` (with 0 instead of 1)—so that the actual disk access only occurs when `f_open()` is called.

2. Re-registering the driver (`FATFS_LinkDriver`) and path mismatches (`USERPath`)
• What was happening: The `MX_FATFS_Init()` function, executed at microcontroller startup, had already linked `USER_Driver` and stored the assigned logical drive in the global `USERPath` array (e.g., "0:/" or "1:/", 
if a second interface, such as USB, is enabled in the project). Calling `FATFS_LinkDriver` again created a duplicate drive entry, corrupted the `disk.drv[]` table, and triggered a `HardFault`. Furthermore, using a hardcoded path like "0:/..." 
would result in an `FR_NOT_ENABLED` (`NO_WORKAREA`) error if the driver had actually been linked to "1:/".
• Rule: Never manually call `FATFS_LinkDriver` a second time; always use the `USERPath` system buffer—declared in `fatfs.h`—and concatenate it with the filename (e.g., "1:/RASING1.TXT" or "0:/RASING1.TXT").

3. Avoiding the use of `HAL_SPI_TransmitReceive()` and `HAL_GetTick()` within the SD driver
• What was happening: Within a FreeRTOS task—while high-priority DMA interrupts (I2S2 for audio and SPI5 for the display) are running in parallel—calls to `HAL_SPI_TransmitReceive()` and wait loops based on `HAL_GetTick()` can become prolonged or end up stuck due to `HAL_LOCK` flag contention.
• Rule for `user_diskio.c`: SPI byte exchange within the SD driver should be performed directly via the `SPIx->SR` and `SPIx->DR` registers, using a local timeout counter (set to 1500).
4. Strict SD card initialization protocol via SPI (a mandatory procedure for `USER_initialize`).
Any future `user_diskio.c` you write will reliably support various types of cards (SD v1, SD v2, and SDHC up to 32 GB) provided you strictly follow these 6 steps from the SD SPI standard:
1. Low initial clock speed (100–400 kHz): According to the SD standard, a card cannot operate at megahertz frequencies immediately upon power-up. Start by setting the SPI prescaler to `SPI_BAUDRATEPRESCALER_256` (~312 kHz), and only switch to `SPI_BAUDRATEPRESCALER_16` (~5 MHz) after successful initialization.
2. 80 dummy clock cycles with CS high: Set CS = 1 (`SD_CS_HIGH()`) and send 10 bytes of `0xFF` (80 SCK clock cycles). This transitions the card's controller from the native 4-bit SD mode to SPI mode.
3. Reset to Idle state (CMD0): Set CS = 0 and send the 6-byte sequence `0x40, 0x00, 0x00, 0x00, 0x00, 0x95` (the CRC `0x95` is mandatory for CMD0). The card should respond with `0x01` (In Idle State).
4. Voltage and version check (CMD8): Send CMD8 with an argument of 0x000001AA and a CRC of 0x87.
	• If the card responds with 0x01, read the 4-byte R7 response: if the last two bytes are 0x01 and 0xAA, it is an SD v2 / SDHC card.
	• If the card returns an error (0x05), it is an older SD v1 or MMC card.
5. Exiting sleep mode (ACMD41): Repeatedly send the command pair CMD55 (0x77) + CMD41 (0x69) with an argument of 0x40000000 (the HCS bit for SDHC) until the card returns 0x00 (Ready).
6. Block addressing check (CMD58): For an SD v2 card, read the OCR register using the CMD58 command. If bit 30 (0x40 in the first byte of the response) is 1, the card uses block addressing (CT_BLOCK, where the sector number is passed directly); if it is 0, it uses byte addressing (sector * 512).
5. Hardware Requirements for SD Card SPI Lines

• Pull-up resistor on the MISO line (PE5): Until the card is initialized, its DO (MISO) output remains in a high-impedance (Hi-Z) state. Without a pull-up resistor connected to 3.3V, the controller will read random noise instead of 0xFF.
• FAT32 file system: The standard FatFs library (excluding exFAT support) only works with cards formatted in FAT32. (Note: Cards with a capacity of 64 GB or larger come pre-formatted in exFAT and must therefore be reformatted to FAT32.)

## 📜 License & Credits

Developed by **AVKROBOTICS** — Kyiv, Ukraine, 2026.  
Feel free to fork, study, and adapt this architecture for your own STM32 embedded graphics and audio projects.
