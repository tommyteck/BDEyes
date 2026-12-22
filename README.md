# BD Eyes

*By TomTek Designs*

Two **Waveshare RGB-Matrix** HUB75 panels, each driven by its own ESP32-S3 board. They work as a **Left** and **Right** pair. Two controller boards are supported. Pick one with `CONTROLLER_BOARD` in `Config.h`:

- **Seengreat RGB-Matrix-HUB75-S3** (the default): the panel plugs onto the board's 2x8 header (or a ribbon cable to its box header). ESP32-S3-WROOM-1-N16R8, WiFi. Pins from [Seengreat's wiki](https://seengreat.com/wiki/214/). Radar TX goes to the IO46 breakout pin.
- **Waveshare ESP32-S3-RGB-Matrix**: the panel plugs into the board's HUB75 connector. WiFi.
- **Waveshare ESP32-S3-ETH**: the panel is jumper-wired to the 40-pin header. 16 MB flash, 8 MB PSRAM, Ethernet.

## What it looks like

Each picture shows the Left panel and the Right panel side by side on 96 × 48 panels, drawn with the same code as the web page's live preview (which matches the panel firmware).

![The looks: Eyes, RTA Spectrum, Scoreboard, Flag and Images](docs/images/looks.png)

### Eye styles

Both eyes look, blink and wink together; the Left board drives the motion and the Right board follows it.

![Eye styles: Classic, Bette Davis, Cleopatra, Sexy, Cartoon and a Cartoon wink](docs/images/eye-styles.png)

### Follow people

With an HLK-LD2450 radar on the Left board, the eyes look at the person it sees. Each eye turns from its own panel, so for someone close they turn in toward each other.

![Follow people: someone close in front, and someone off to the right](docs/images/follow-people.png)

### Scoreboard

Home team on the Left panel, Away on the Right, fed from Q-SYS (ESPN, the NFL Game Day Controller plugin, or pins). The team logos uploaded to the board show where these pictures have plain team-colour badges.

![Scoreboard: Pregame, Game live, Red Zone, Halftime and Final](docs/images/scoreboard.png)

### Radar area

The room from above as the radar sees it: the 120°, 6 m fan with a ring every metre and a line every 30°, each person a numbered dot with a short trail, and the followed person ringed.

On the board's web page (Content card, under Eyes), with each person's distance, side and speed:

![Radar area on the web page](docs/images/radar-web.png)

On the Q-SYS plugin's People page (the picture the plugin draws):

![Radar area in the Q-SYS plugin](docs/images/radar-qsys.png)

## Wiring: ESP32-S3-ETH → panel HUB75 input

| HUB75 | GPIO | HUB75 | GPIO |
|---|---|---|---|
| R1 | 15 | R2 | 18 |
| G1 | 16 | G2 | 21 |
| B1 | 17 | B2 | 38 |
| A | 39 | B | 40 |
| C | 41 | D | 42 |
| E | 47 | LAT / STB | 48 |
| OE | 2 | CLK | 1 |
| GND | GND (all GND pins on the HUB75 connector) | | |

These pins avoid the W5500 (GPIO 9–14), the TF card (GPIO 4–7), the strapping pins and the UART. Leave the camera unplugged. Power the panel from its own 5 V supply through the VH4 socket, not from the board, and join the grounds.

## Web page

Same look, layout and common controls as DMXinator, with the cards in the same order:

| Card | What's in it |
|---|---|
| **Live output** | What the panel is showing right now (eyes, spectrum, game, images) and status tiles |
| **Network** | Hostname; Addressing (DHCP or a static IP, subnet mask, gateway and DNS, used on Ethernet and WiFi); WiFi network with scan and forget; Pair (this board is Left or Right); MAC address |
| **Content** | The **priority list**: Priority 1, 2 and 3, each Scoreboard, RTA Spectrum, Eyes, Images or None, plus how long the Scoreboard stays after Final. Shows which look is on and why each slot is or isn't ready. Below it, the settings of each listed look: eye style and iris colour; slideshow, library and upload; game style, Q-SYS details, team logos and upload |
| **Input** | The AES67 network audio stream behind the RTA Spectrum, and when the RTA counts as ready: silence level, how long silent, stream lost timeout |
| **Matrix Display** | Panel model, scan rate, driver chip, clock phase, brightness |
| **RTA Spectrum** | Sensitivity, bass in the middle. Shown only while the spectrum is in use, like DMXinator's VU meter section |
| **Tools** | Test pattern, export / import settings, reboot, factory reset, firmware upload |

- Settings changes collect in a **Save / Discard** bar at the bottom of the page. Changes that need a restart show a **Reboot now** banner.
- Only one card is open at a time, and the top menu opens the card it jumps to.

### Firmware update over the network

1. In the Arduino IDE, choose **Sketch → Export Compiled Binary**.
2. In **Tools → Upload firmware**, drop in `BDEyes.ino.bin`. Use the plain `.bin`, not the merged one.

The board refuses a `.bin` built for another board, or one that isn't BD Eyes. This works once the board has been flashed over USB with this partition table.

### Network audio

- Leave **Channels** at 0, and BD Eyes reads the channel count from the stream itself (from the RTP timestamps).
- If several streams share the multicast group, it follows the first one it hears and ignores the others.

## Panel models

Pick the model on each board's web page under **Panel**. Saving restarts the board.

| Model | Size | Default scan |
|---|---|---|
| RGB-Matrix-P2.5-96x48-F | 96 × 48 | 1/24 |
| RGB-Matrix-P5-64x32, P2.5-64x32, P4-64x32, P3-64x32 | 64 × 32 | 1/16 |
| RGB-Matrix-P3-64x64-F, P2.5-64x64, P2-64x64, P3-64x64 | 64 × 64 | 1/32 |
| RGB-Matrix-P4-80x40 | 80 × 40 | 1/20 |

- **Scan rate:** Auto uses the model's own rate. 1/16, 1/20, 1/24 or 1/32 can be forced. A scan of height ÷ 2 is the standard layout. A scan of height ÷ 4 (a 64 × 64 panel at 1/16) is a *four-scan* panel, and BD Eyes remaps it in software. If that image comes out in stripes, change `FOUR_SCAN_PIXEL_BASE` in `Config.h` (16 → 8 or 32). Other combinations are refused.
- **Driver chip:** Shift register (standard) for Waveshare's panels. Try FM6126A on other panels that stay black.
- **Row decoder:** Waveshare's 96x48 panel comes in two versions. **V2 needs SM5368** (the default for the 96x48 model, and run at 16 MHz, as in Waveshare's ESP32 Arduino guide); with the wrong decoder the panel stays black apart from a few stray rows at power-up. V1 uses Standard (74HC138).
- **Clock phase:** invert it if the picture is shifted by a pixel or has colour fringes.
- Eyes, spectrum, game layout and text all scale to the panel. Team logos are square: 32 px on 96×48 and 64×64, 24 px on 80×40, 16 px on 64×32.
- Images and logos are saved at the size of the panel they were made for. After a model change, ones made for another size stay stored but aren't shown. The image list greys them out.

## Modes

| Mode | What it does |
|---|---|
| **Eyes** (built-in) | Eyes drawn in code, so they take no storage and fit every panel size. They blink (sometimes twice), glance around, the pupils "breathe", and they narrow slightly when looking down. Both eyes move together. You pick the **eye style** and the iris colour:<br>**Classic**: the original almond eyes with quick glances.<br>**Bette Davis**: big rounder eyes under heavy lids, long lashes, mauve shadow, slow knowing looks.<br>**Cleopatra**: almond eyes lifted at the outer corner, thick lapis liner with a winged flick, a gold line, blue shadow.<br>**Sexy**: half-closed sultry lids, smoky magenta shadow, long lashes, slow blinks, lingering looks, a wink every 12–30 s.<br>**Cartoon**: big round eyes, huge pupils, two sparkles, a squash-and-stretch blink, a startled stare every 8–20 s. |
| **Images** | Slideshow of uploaded JPG / PNG / GIF / WebP. Animated GIF/WebP keep their timing. `name_L` / `name_R` make a pair, with one half on each panel. |
| **Spectrum** | 24-band audio spectrum from an **AES67** stream (Q-SYS AES67 transmitter, or Dante in AES67 mode). Left analyses channel 1 and Right channel 2. Bass can meet in the middle. |
| **Flag** | The US flag on each panel: 13 stripes, 50 stars, drawn in code at the real 1.9 : 1 shape and centred. With **Wave** on (Content card, default) it ripples gently, and both panels ripple together on Left's clock. Off shows it still. |
| **Scoreboard** | Home team on Left, away team on Right: HOME/AWAY, logo, team, name, record, possession and a status line (or logos only). The data is pushed by Q-SYS. Scoring events play an animation. |

### Content priority list

The panels show the **first look in the list that is ready**:

| Look | Ready when |
|---|---|
| **Scoreboard** | from **Pregame** until **Scoreboard after Final** minutes (default 30) after **Final** |
| **RTA Spectrum** | network audio is arriving and not silent: quieter than **Silence level** (default −50 dBFS) for **Silent for** seconds (default 10), or no packets for **Stream lost after**, hands over to the next look. It comes back as soon as the audio does |
| **Eyes**, **Images**, **Flag** | always |

The time after Final is counted from when the game actually went Final: the Q-SYS plugin (1.5.1 and later) sends `finalAgo` with the game, so a board that restarts doesn't start the time again. If the plugin itself starts when the game is already Final, it takes kickoff + 3 h 10 min (ESPN source), or treats the game as long over when the kickoff isn't known.

For example **1 Scoreboard → 2 RTA Spectrum → 3 Eyes**: the Scoreboard from Pregame until 30 minutes after Final; otherwise the RTA while audio plays; otherwise the Eyes. When the next game goes to Pregame, the Scoreboard comes back. If nothing is ready, the last look in the list shows. A look after Eyes, Images or the Flag never shows, as they're always ready (the page warns about this).

A board updated from an older version builds its list from its old settings: Scoreboard first, then its Input and Built In looks. An empty slot saved by 2.0.0 or earlier (stored as 4) stays empty after the update to 2.1.0, where 4 now means Flag.

**By hand:** a short press of the **BOOT** button on Left, a Q-SYS **Look** button, or `/api/mode?mode=` 0 Images, 1 Eyes, 2 RTA Spectrum, 3 Scoreboard, 4 Flag shows that look until the priority list changes its mind (the next Pregame, audio starting or stopping …). `mode=auto` hands back to the list straight away.

## Network

- **ESP32-S3-ETH:** with a cable plugged in, BD Eyes uses **Ethernet** and WiFi stays off. Pull the cable and it joins the saved WiFi network, or starts the setup access point if no network is saved. Plug the cable back in and it moves back to Ethernet. The panel shows the new address for 5 seconds each time.
- At start-up it waits up to 3 s for a cable link, then up to 8 s for a DHCP address. With a static IP, the link alone is enough.
- **Addressing** (web page → Network): **DHCP** or **Static IP** (IP address, subnet mask, gateway, optional DNS). Ethernet and WiFi both use it. Give the Left and Right boards different addresses. Saving restarts the board.
- **Locked out by a wrong address?** Once the board is running, hold **BOOT** for 3 seconds. It switches back to DHCP and restarts. Don't hold BOOT while powering up: that puts the chip in firmware-download mode instead.
- The AES67 receiver re-joins the stream after each switch. Wired Ethernet is the better choice for the Spectrum mode.
- Boards without Ethernet (the RGB-Matrix board) use WiFi, or the setup access point.

## Left / Right sync

- Both boards run **the same firmware**, and both need the same version: sync packets from a different version are ignored. On each board's web page, under **Panel → This board is**, set one to **Left (leader)** and the other to **Right (follower)**. The board restarts.
- Left sends the show state to Right over UDP port **5605**, about 30 times a second: mode, brightness, eye pose and colour, current image, spectrum settings and game data. The eyes blink and look together.
- **Both panels change look together.** When the priority list (or a pick by hand) changes the look, Left announces it 0.3 s ahead with a countdown in every packet, and both panels switch when it runs out, so network delay doesn't put one ahead of the other. Right also keeps its audio receiver running whenever Left does, so its RTA bars are ready the moment the RTA comes up.
- **The eyes move together.** Left stamps every eye pose with its clock and sends each pose twice (with the next packet too), and both panels draw the pose from 0.12 s ago on Left's clock, blending between poses. Late, bunched-up or single lost packets over WiFi then don't put one eye ahead of the other. The web page previews do the same: each board sends its stamped poses and its reading of Left's clock, and both pages draw the pose from 0.3 s ago, so two pages side by side match each other (they run a little behind the panels).
- Use **Left's page** for everything. When you upload or delete an image or logo there, the page also sends it to Right.
- If Right loses Left for 3 seconds, it keeps running on its own with its own saved settings.
- Hostnames: `bdeyes-left.local` and `bdeyes-right.local`.

## Arduino IDE setup

1. **Boards Manager:** *esp32 by Espressif Systems* 3.x (Waveshare tested 3.3.7).
2. **Library Manager:** install **ESP32 HUB75 LED MATRIX PANEL DMA Display** (mrcodetastic), plus **Adafruit GFX Library** when prompted, and **ArduinoJson** (version 7) by Benoit Blanchon.
3. **Tools menu:**

| Setting | Value |
|---|---|
| Board | **ESP32S3 Dev Module** for the ETH board (the RGB-Matrix board has its own *Waveshare ESP32-S3-RGB-Matrix* entry) |
| USB CDC On Boot | Enabled |
| Flash Size | **16MB (128Mb)** (the boards in use have 16 MB; the Waveshare board entry defaults to 32 MB) |
| Flash Mode | QIO 80MHz |
| PSRAM | OPI PSRAM |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)**. The IDE checks the sketch size against this menu; the real layout comes from `partitions.csv` in this folder (two 3 MB app slots for web firmware updates + ~9.9 MB for images) |

If the board boot-loops with *"Detected size(16384k) smaller than the size in the binary image header"*, Flash Size is set too large.

4. Flash **both** boards with the same sketch.

## First start (each board)

1. The panel shows **WiFi setup / BDEyes-Setup-xxxxxx / 192.168.4.1**, where xxxxxx is the end of the board's MAC address (so each board has its own setup network).
2. Join that network (password `tomtek123`). The page opens on its own, or browse to `http://192.168.4.1`.
3. Under **Network**, enter your 2.4 GHz WiFi network and click *Save*. The board joins straight away; the setup network then closes and the panel shows the new address. If it can't join, the Network card says why and it retries every minute.
4. On the second board, set **Panel → Right (follower)**. Both boards default to Left.

## Q-SYS → Scoreboard

Home is on the **Left** display and away is on the **Right**:

| | Left display | Right display |
|---|---|---|
| Top line | `HOME` + possession arrow | `AWAY` + possession arrow |
| Beside the logo | score (big), team code + record, team name | score (big), team code + record, team name |
| Bottom line | game status text | game status text |

The logo sits on the outer edge of each display. The possession arrow sits at the inner end of the top line and points out toward the team with the ball. A team name or status text that's too long for its space scrolls.

Send HTTP to the **Left** board. GET or POST both work, and any subset of fields can be sent:

```
http://bdeyes-left.local/api/game?home=KC&homeName=Kansas City Chiefs&homeRecord=9-3
     &away=LAR&awayName=Los Angeles Rams&awayRecord=7-5
     &possession=home&status=live&statusText=Q2 8:42  2nd %26 7
```

| Field | Values |
|---|---|
| `home`, `away` | team codes, which are also the logo names (KC, LAR …) |
| `homeName`, `awayName` | full team names, up to 23 characters |
| `homeRecord`, `awayRecord` | e.g. `9-3`, up to 7 characters |
| `possession` | `home`, `away` or `none` |
| `homeScore`, `awayScore` | numbers, shown big beside the logo from Game Live on |
| `status` | `pregame`, `live`, `redzone`, `touchdown`, `score`, `final` or `none` |
| `statusText` | bottom line on both displays, up to 31 characters |
| `eventTeam` | the team that scored, for `touchdown` / `score` (default: the team with possession) |
| `homeColor`, `awayColor` | optional team colours as hex (e.g. `e31837`); otherwise they come from the ESPN team list |
| `show` | older scripts: `1` shows the Scoreboard by hand, `0` hands back to the priority list. Not needed: the Scoreboard comes up by itself from `pregame` |


`period`, `clock`, `phase` and `event` are still accepted and stored for later use.

**What each status does:**

| Status | Look |
|---|---|
| Pregame | No score: the team code is shown big instead. No possession arrow |
| Game Live | Possession arrow shown |
| Red Zone | The display of the team with the ball pulses a red frame, and its HOME/AWAY line turns red. The status line is red on both displays |
| Touchdown | Plays `touchdown_KC` (the event plus the team) from Images, or `touchdown`. If neither exists, the scoring team's logo flashes. Then it returns to the scoreboard |
| Score | Same as Touchdown, using `score_KC` / `score` |
| Final | No possession arrow; the top and bottom lines turn white |

The animation plays once when the status *changes* to Touchdown or Score, so sending the same status again doesn't repeat it. It runs full-screen on both panels for *Scoring animation seconds*.

**Logos:** use *Add image → Team logo* and name each logo with its team code. A logo is `height − 16` square, at most half the panel width: 32 × 32 on 96×48 and 64×64, 24 × 24 on 80×40, and 16 × 16 on 64×32. Logos can be animated.

### Teams from ESPN

Under **Content → Scoreboard → Teams from ESPN**, click **Refresh teams and logos from ESPN**:

1. The **board** downloads the team list from `https://site.api.espn.com/apis/site/v2/sports/football/nfl/teams`. The board has to do this step, because ESPN's API blocks web pages from reading it. It keeps the code, full name, colour and alternate colour of every team in `/teams.json`.
2. The **web page** then downloads each team's logo from ESPN's image server, shrinks it to the panel's logo size, and saves it on both panels, named by team code. A web page is allowed to read those images.

**Logo style** picks the ESPN version. The *Scoreboard, for dark backgrounds* version is simplified for small sizes and drawn for a black background, so it's the best fit for LEDs.

What the team list is used for:

- **Team colour:** the HOME / AWAY line shows the team's colour. When a team's main colour is too dark for black LEDs (the Jets' green, the Bears' navy), its alternate colour is used instead, or the main colour is brightened.
- **Team name:** when Q-SYS sends a team code without `homeName` / `awayName`, the full name comes from the list.
- **Q-SYS can override** the colours with `homeColor=e31837` / `awayColor=003594` (hex). That colour stays until the team changes.

Refresh once a season, or whenever a logo changes. The ESPN API isn't official, so it could change without notice. If a refresh fails, the saved list and logos are kept.

In the Q-SYS NFL Game Day Controller, the natural place for this is wherever it updates the scoreboard and the score triggers. It would need an `HttpClient.Download` to that URL.

## RTA levels from Q-SYS

Instead of a network audio stream, the RTA Spectrum can show levels worked out by **Q-SYS RTA - Band-Pass** components. Only the band levels cross the network (a small UDP datagram 20 times a second), so WiFi loss and delay don't matter, and both panels change together.

1. Add an **RTA - Band-Pass** component per side (1/3 octave works well), feed it the left (and right) audio, and set its **Script Access** to Script or All.
2. In the BD Eyes plugin's **RTA** page, pick the **Left RTA**. Only Left set: the same bars on both panels. Left and **Right RTA** set: stereo, left on the Left panel, right on the Right.
3. Put the **RTA Spectrum** in the Content priority list.

The plugin reads each RTA's `rms` levels and `frequency` centres, folds them into the board's 24 bars (45 Hz – 16 kHz) and sends `BDRTA L v,...,v [R v,...,v]` (dBFS; +20 dB on a Q-SYS meter = 0 dBFS) to the Left board on **UDP 5606**. The Left board passes the right side to the Right panel in its sync packets. While levels arrive (newer than 1 s) they're shown instead of the board's own analysis, and the silence settings work on them the same way. The Input card and Network audio tile say "Q-SYS RTA".

## Follow people (HLK-LD2450 radar)

The eyes look at people in the room. A Hi-Link **HLK-LD2450** 24 GHz radar reports where up to three people are (X/Y in mm, out to about 6 m, ±60°); the Left board picks one and both eyes turn toward them.

**Wiring (Left board only)** - the ESP32-S3-RGB-Matrix's 4-pin GPIO header (U8 in Waveshare's schematic) has IO45, IO46, 3V3 and GND, **no 5 V**:

| LD2450 | Connect to |
|---|---|
| TX | IO46 (GPIO header) |
| GND | GND (GPIO header) |
| 5V | the 5 V supply that powers the board and panels (not the header's 3V3) |
| RX | not needed (leave IO45 free: it's a strapping pin) |

The radar needs 4.5 - 5.5 V (about 90 mA), so 3.3 V won't run it. Its serial lines are 3.3 V, so TX goes straight to IO46. The radar's ground must be shared with the board (the header GND does that). 256000 baud, set in `PeopleTracker.cpp`; the pin is `RADAR_RX_PIN` in `Config.h`.

**Mounting** - midway between the two panels, facing the room, upright (as Hi-Link's manual shows for wall mounting). Set **Panel spacing** (centre of the Left panel to centre of the Right panel) on the Content card under Eyes: each eye turns from its own panel, so for someone close they turn in toward each other (held to a sensible amount so they don't cross too far). Walk to your right: the dot on the page's radar view and the eyes should go right; if they go left, turn on **Swap left and right**.

**Who is followed** - the nearest person, and then the same person while they move, even if someone else comes closer. When no one is seen the eyes hold the last spot for 3 s (the radar loses people who stand very still), then go back to wandering. The eyes still blink, wink and glance a little around the face while following.

**Settings** - `followPeople` (on), `radarMirror` (off), `panelSpacingMm` (900). Status: `radarConnected`, `radarPeople`, `radarFollowing`, `radarFollowX`/`radarFollowY` (mm, as seen facing the panels), `radarFrames`. `/api/live` adds `people` `[[x,y,speed],..]` (speed in cm/s) and `follow` `[x,y]`; `/api/radar` returns just those, with `connected`, for Q-SYS.

**Radar area** - the web page (Content card, under Eyes) and the plugin's People page draw the room from above as the radar sees it: the 120°, 6 m fan with a ring every metre and a line every 30°, the panels and radar at the top, each person a numbered dot in their own colour (1 green, 2 amber, 3 blue) with a short trail, and the followed person ringed. The web page also lists each person's distance, side and speed. The plugin draws the picture itself (a PNG on a button, 4 times a second, only when someone moves).

Q-SYS: the plugin's **People** page has Follow people, Swap left / right, Panel spacing, the radar status, and **PeoplePresent** / **PeopleCount** / **RadarConnected** output pins (handy for occupancy).

Both boards need firmware 2.2.0: the eye pose sent from Left to Right now carries how far the eyes turn in.

## AES67 notes

- **Stream format:** AES67 (L24, 48 kHz) is what the receiver is built for. It also works out other RTP PCM streams by itself: 16-bit (L16) or 24-bit, channel count, packets up to 4 KB, and a sample rate of 32, 44.1, 48, 88.2 or 96 kHz, measured from how fast samples arrive. Set the multicast address, port and channel (count 0 = detect) under **RTA Spectrum**. The Right board gets these settings from the Left.
- **Packet sizes may vary:** RTP payload types 10 and 11 (16-bit, 44.1 kHz, stereo or mono) are recognised straight away. Other payload types are worked out from back-to-back packets, and senders that split audio into packets of different sizes work too.
- **One stream at a time:** the receiver locks to the first stream (SSRC) it hears on the group and ignores any others.
- **Lost packets** are counted by RTP sequence number. The spectrum is worked out only from unbroken stretches of audio, so a lost packet doesn't smear noise across the bars. Under heavy loss it analyses anyway, rather than freezing.
- **The RTA Spectrum card** shows the stream as received: channels, L16 / L24, sample rate, samples per packet (packet time), packets/s, lost/s and %, payload size and type, and peak level. Every 10 s the Serial Monitor prints the same as an `[AES67]` line.
- **Unicast works too:** send the RTP stream straight to the board's IP address on the same port. The multicast address is then not used.
- **If nothing shows**, the RTA Spectrum card's stream line says how far packets get: "Nothing received" (with the socket result), "packets arriving but none are RTP audio", or "working out the format" (with the packet size and type).
- **Network:** use IGMP snooping on the switch. Over WiFi, use a quiet SSID; 1 ms packet time or longer works best.

## Panel troubleshooting

| Symptom | Try (web page → Panel) |
|---|---|
| Panel black | Check the 5 V supply on the panel's VH4 socket. Then set Driver chip → FM6126A |
| Image shifted 1 px / coloured fringe | Clock phase → Invert |
| Rows doubled / image repeated in bands | Wrong scan rate: try the other one the page offers |
| Four-scan image in stripes | `FOUR_SCAN_PIXEL_BASE` in `Config.h` → 8 or 32 |
| Flicker or sparkles | `PANEL_CLOCK_SPEED` in `Config.h` → `HZ_8M` |

The **Test pattern** button shows six colour bars, a white border and a diagonal line from the top-left corner.

## Files

| File | Purpose |
|---|---|
| `BDEyes.ino` | mode switching, Left→Right state, BOOT button |
| `Config.h` | pins, defaults, network names |
| `PanelModels.h` | the selectable panel models and driver chips |
| `Panel.*` | HUB75 driver, frame buffer, text cards, test pattern |
| `EyesMode.*` | eye animation: glances, blinks, winks, startled stares |
| `EyeStyles.*` | the eye styles: shape, lids, lashes, liner, shadow, timing, and the drawing code (the web page preview is a copy of it) |
| `ImagePlayer.*`, `TtiClip.*` | Images mode, `.tti` playback |
| `Aes67Receiver.*`, `SpectrumMode.*` | AES67 RTP receiver, FFT, spectrum bars |
| `GameMode.*` | scoreboard layout, status looks, scoring events |
| `TeamInfo.*` | ESPN team list: download, save, team colours |
| `SyncLink.*` | Left/Right UDP link |
| `NetLink.*` | Ethernet (W5500) / WiFi / setup AP, live switching |
| `WebPortal.*`, `WebPage.h` | API and web UI (DMXinator style) |
| `Settings.*`, `SharedState.h`, `App.h`, `ImageFormat.h` | settings and shared types |
| `partitions.csv` | 16 MB layout: 2 × 3 MB app (web firmware update) + ~9.9 MB LittleFS |

## Power meter (estimated)

The **Power (est.)** tile in Live output shows about how many watts each board and its panel draw from that board's own supply, as a share of **Power supply (mA at 5 V)** (Matrix Display card, 3000 mA by default: a USB-C PD supply gives 3 A at 5 V). The highest reading of the last 2 seconds is a tick on the bar. The bar turns orange at 85 % and red above 100 %. The Q-SYS plugin shows the same tile for the Left board.

There is no current sensor, so this is an **estimate**, worked out the way DMXinator does it:
- the light in the frame being shown, CIE-corrected the way the panel library drives the LEDs (a white pixel at full counts 1, a dark one 0), averaged over the panel;
- times the brightness;
- scaled to the panel model's rated watts (`ratedWatts` in `PanelModels.h`: Waveshare's 20 W for the 96x48, or its recommended supply for models with no rating);
- plus `POWER_IDLE_WATTS` (1.5 W in `Config.h`) for the ESP32 with WiFi and the panel's driver chips with the panel dark.

The hint under Power supply shows what full white could draw at the current brightness, and warns when that's more than the supply, with the brightness that keeps it inside. Panels vary, so measure once with a USB-C power meter (dark panel, then a full white test at full brightness) and adjust `POWER_IDLE_WATTS` and the model's `ratedWatts` to match.

`/api/status` reports `watts`, `peakWatts`, `ratedWatts` and `supplyWatts`. Setting: `supplyMa` (500 to 20000).

## Web API

| Method | Path | Notes |
|---|---|---|
| GET | `/api/status` | everything the page shows |
| POST | `/api/mode` | `mode` 0 Images, 1 Eyes, 2 RTA Spectrum, 3 Scoreboard, 4 Flag (by hand), `auto` = back to the priority list |
| GET/POST | `/api/game` | see above |
| GET | `/api/teams` | saved ESPN team list: code, name, colour, alternate colour, display colour |
| POST | `/api/teams/refresh` | download the team list from ESPN now |
| POST | `/api/settings` | `brightness`, `slideSeconds`, `slideshowOn`, `eyeColor` (#rrggbb), `eyeStyle` (0 Classic, 1 Bette Davis, 2 Cleopatra, 3 Sexy, 4 Cartoon), `aesGroup`, `aesPort`, `aesChannels`, `spectrumGain`, `spectrumMirror`, `gameStyle`, `eventSeconds`, `priority1` … `priority3` (0 Images, 1 Eyes, 2 RTA Spectrum, 3 Scoreboard, 4 Flag, 5 none), `flagWave`, `finalHoldMinutes`, `silenceDb`, `silenceSeconds`, `audioTimeoutMs`, `side`, `supplyMa`, `panelModel`, `panelScan`, `panelDriver`, `clockPhaseInvert` (these last five restart) |
| POST | `/api/upload?name=[&kind=logo]` | multipart `.tti` |
| GET | `/api/file?name=[&kind=logo]` | raw `.tti` |
| POST | `/api/network` | `staticIp` 0/1, `ipAddress`, `subnetMask`, `gatewayAddress`, `dnsAddress` (restarts) |
| POST | `/api/show`, `/api/next`, `/api/delete`, `/api/test`, `/api/wifi`, `/api/restart` | |

## `.tti` format

Little-endian. Header: `"TTI1"`, `uint16 width`, `uint16 height`, `uint16 frameCount`, `uint16 reserved`. Each frame: `uint16 delayMs`, `uint16 reserved`, then `width × height` RGB565 pixels, row by row.
