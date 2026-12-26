# Snapshot Camera

A small solar camera for your own gate or front door, that you can print and build yourself. When something moves, it takes one picture and sends it over your home Wi-Fi to an album on a computer in your home, behind a password that you choose. By LoRa it only says that something moved, to a [home receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. The receiver can pass that on to [Boodskap](https://boodskap.io), an IoT platform. Pictures never take that way.

![The snapshot camera: a solar case on a blue shelf, and below it a housing with a round window, a red light and a white motion dome](docs/images/hero.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!IMPORTANT]
> **Before you hang it up, think of the people it will see.**
> - **Tell everybody who may be seen**, such as family, guests, staff and delivery people, and put a notice where they see it before the camera sees them.
> - **Do not aim it at neighbours**, their door, windows or garden, or at the street.
> - **Never use it in or towards private rooms**, such as bedrooms, bathrooms, changing rooms or guests' rooms, and never in secret.
> - Leave the red light uncovered. It is there so that people know.
>
> Rules on cameras differ from place to place, and housing societies often have their own. Ask before you hang it.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

## What it does

- **One picture when something moves**, 1600 × 1200, about two to three seconds after the movement. While somebody stays, it takes at most three, a minute apart.
- **Pictures stay at home.** The camera sends them only to an address inside your home network, and only to an album that proves it knows this camera's key. The album answers only computers at home.
- **No shared password.** The album does not start until you have chosen your own, and each camera gets its own random key.
- **A red light that the program cannot switch off.** It hangs on the camera board's own supply. If the camera board has power, the light is on, and otherwise there can be no picture.
- **No power, no picture.** The camera board is cut off from the battery the rest of the time. No picture is kept in it, and it records no sound.
- **Can be told to stop.** A setting on the receiver's page turns the pictures off, for a party or a visit.
- **Runs on sunlight**, with a 500 mAh battery inside.

```mermaid
flowchart LR
  M[Motion module] --> A[Always-on board]
  A -- gives power for a few seconds --> C[Camera board and red light]
  C -- home Wi-Fi, pictures --> P[Album on your computer]
  A -- LoRa, 'something moved' --> R[Home receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> B[Boodskap]
  G --> B
```

## Contents

[How it fits together](#how-it-fits-together) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the programs](#loading-the-programs) · [The album](#the-album) · [Assembly](#assembly) · [Where to put it](#where-to-put-it) · [Settings and readings](#settings-and-readings) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Privacy and security](#privacy-and-security) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the camera on a wall: the solar case with battery and radio on top, and the camera housing with the camera board behind its window below](docs/images/cutaway.png)

![Exploded view of the snapshot camera with its parts named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the hand-wired version. Small details on the bought boards are simplified. With the [circuit board](#circuit-board) there is no switch board in the lower housing.

Two boards share the work. The always-on board sleeps, watches the motion module and has the LoRa radio. The camera board has Wi-Fi and needs far more power, so it only gets any for the seconds that a picture takes.

## Parts and cost

The electronics cost about **₹3,605**, plus about ₹670 for printing and assembly, so about **₹4,275** in all. Prices are before delivery, seen in shops or search results in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors. The album needs a computer that is always on, such as a Raspberry Pi.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **3,605** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| Seeed XIAO ESP32S3 **Sense**, with its camera and Wi-Fi antenna ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-esp32s3-sense), was out of stock when we looked) | 1 | 1,390 |
| AM312 infrared motion module ([Robocraze](https://robocraze.com/products/smartelex-am312-pir-motion-sensor)) | 1 | 180 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| Switch parts: AO3401A MOSFET (SOT-23, on an adapter board), BC547 transistor, 5 mm red LED of high brightness, resistors 100 Ω (1), 1 kΩ (2), 10 kΩ (2) and 100 kΩ (4), capacitors 100 nF (1) and 100 µF 10 V (2) | | 60 (est.) |
| **Printing and assembly** | | **670 (est.)** |
| ASA filament, light colour, about 205 g | | 230 |
| Clear glass or acrylic disc, 22 × 2 mm | 1 | 40 |
| Stainless screws: M2.5 × 14 mm pan head (7), M2.5 × 12 mm pan head (4), M2.5 × 10 mm pan head (4), M2.5 × 8 mm pan head (4), M2.5 × 12 mm countersunk with nuts (4), and wall screws 4 × 60 mm pan head with plugs (4) | | 200 |
| Perfboard 30 × 20 mm, thin wire, heat-shrink, neutral-cure silicone, foam tape, thin cable ties | | 200 |

There are several versions of the Sense board, with different cameras. All should work. Newer ones see wider.

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [`snapshot_camera_plate.3mf`](hardware/snapshot_camera_plate.3mf) is a ready-arranged plate with one whole set, for a bed of 256 × 256 mm. [The STEP file](hardware/snapshot_camera.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

**Print the hole gauge first** (`gauge`, or [`motion_hole_gauge.3mf`](hardware/motion_hole_gauge.3mf)). Sellers do not say how thick the motion module's dome is. Find the hole that it just fits, and if that is not 12.5 mm, change `dome_hole` in [`front.part.txt`](hardware/source/front.part.txt).

| File | Copies | Walls, infill | |
|---|---|---|---|
| `bracket` | 1 | **6, 50%** | Prints lying on its side, which makes the corner strong. Do not turn it or print it lighter |
| `front` | 1 | 4, 30% | Window side down |
| `cradle` | 1 | 4, 40% | Holds the camera board |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors |
| `hood` | 1 | 4, 20% | The version from 25 December 2026, 3 mm taller than before |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

Use a 0.4 mm nozzle, 0.2 mm layers and ASA, which stands the sun. A light colour keeps the battery cooler.

## Wiring

This is the hand-wired way. The [circuit board](#circuit-board) below takes the place of most of it. The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

**In the solar case**

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end, and 1N4733A zener, striped end |
| 1N5819, striped end | XIAO nRF52840 5V |
| 1N4733A plain end, panel − | GND |
| Battery + and −, through the plug | XIAO nRF52840 BAT+ and BAT− pads |

**On the switch board**, a piece of perfboard in the lower housing. Six wires come down to it: BAT+, D6, D0, D7, 3V3 and GND.

| Part | From | To |
|---|---|---|
| AO3401A | Source: BAT+ | Drain: camera board BAT+ pad |
| 100 kΩ, and 100 nF beside it | AO3401A gate | BAT+ |
| 10 kΩ | AO3401A gate | BC547 collector |
| BC547 | Emitter | GND |
| 10 kΩ | D6 | BC547 base |
| 100 kΩ | BC547 base | GND |
| 100 µF | Camera board BAT+ | GND |
| 1 kΩ | Camera board D1 | D0 |
| 100 kΩ | D0 | GND |
| 1 kΩ | 3V3 | Motion module + |
| 100 µF | Motion module + | GND |
| 100 kΩ | D7, which is also the motion module's OUT | GND |

The camera board's BAT− pad and the motion module's − go to GND.

**The red light**, straight at the camera board: 3V3 pin of the XIAO ESP32S3 to 100 Ω, to the LED's long leg, and its short leg to GND. Do not move it to another pin. That is what keeps it honest.

> [!IMPORTANT]
> **Cut the XIAO nRF52840's D0 pin before you join it to the radio board.** The radio board has a 10 kΩ resistor from D0 to 3V3 and a small button from D0 to GND. With the pin in place the camera's answer would be misread, and the battery would drain faster. We read this in Seeed's board files and have not measured it.
>
> 1. With the USB socket at the top, D0 is the first pin on the left. Cut it flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that one pin out instead.
> 2. Solder the wire to D0 on the XIAO itself.
> 3. Join the boards. With no battery, no USB and nothing else on D0, measure between D0 and 3V3. If the meter shows about 10 kΩ, the pin still touches: take the boards apart and look again.

> [!WARNING]
> **Never connect USB to the camera board while the battery is plugged in.** Its charger would push current back through the switch into the battery, past the heat switch. Unplug the battery first.
>
> The motion module takes 3.3 V only, whatever its seller says. The BAT pads are under both XIAO boards: solder the always-on board's before the radio board covers them.

**Test the switch before you connect the camera board.** With the battery wires on a 3.7 V supply and nothing on D6, the camera's BAT+ wire must show almost 0 V. Touch D6 to 3V3, and it must show nearly the supply's voltage. If it is on all the time, source and drain are swapped.

## Circuit board

The pictures of the board are [at the top of this page](#snapshot-camera).

The board replaces the wiring above, apart from the red light, which stays at the camera board. The radio boards are the same bought ones, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/snapshot_camera_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

It is 52 × 40 mm and lies on the tray in the solar case, so the switch board in the lower housing goes away. Against the hand wiring it adds protection for a reversed battery, and it uses ceramic capacitors (two of 47 µF) in place of each 100 µF one.

- **Files**, in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, a STEP model, and in `fabrication` the [Gerber files](hardware/pcb/fabrication/snapshot_camera_gerbers.zip), [schematic](hardware/pcb/fabrication/snapshot_camera_schematic.pdf), [assembly drawing](hardware/pcb/fabrication/snapshot_camera_assembly_drawing.pdf), parts list and placement list.
- **To order**: 2 layers, 1.6 mm, lead-free finish. Shop part numbers are left empty in the parts list, because we could not check them. Compare the pin order of the transistors that you buy with the schematic.
- **By hand**: the plugs, the XIAO and the radio board. The small parts can be fitted by the board maker.

| Plug | For |
|---|---|
| BATTERY (small, JST PH, 2 pins) | The cell. Check + and − with a meter first |
| SOLAR (JST XH, 2 pins) | The panel |
| HEAT SW (JST XH, 3 pins) | The heat switch, on the outer two |
| CAMERA (JST XH, 6 pins) | The cable down to the housing: 3V (motion module +), − (motion module −), MO (motion module OUT), D1 (camera board D1), − (camera board BAT−), C+ (camera board BAT+) |

**Order of work**

1. Solder the small parts, then the sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO nRF52840, standing straight down. Put the XIAO on with the wires through the two inner holes, and see that + and − match the board. The wires must not touch each other or another pad. Solder the 14 pins and then the two wires, and cut them short, to 2 mm or less.
3. Solder two 1 × 7 pin rows for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. The D0 pin needs no cut here, because the board does not join it. Fit the antenna.
4. With no battery near, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. First power from USB only, without the battery. Load the program. Check the battery's polarity with a meter, unplug USB, and then plug it in.

The board lies on 2.5 mm thick foam tape that does not conduct, held by the tray's cable ties. No screws there, because the cell is right below. Push the bare cable up through the 6 mm hole first, and fit its plug after that. It needs the taller hood in this repository.

## Loading the programs

There are two programs, one for each board. Both load from the Arduino IDE over USB-C. In Preferences, add these board addresses:

```
https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

**The camera board, first of all.** It may come with a sample program that works as a webcam, so load ours before you use it. No battery may be connected.

1. In Boards Manager, install **esp32 by Espressif** (it compiles with 3.3.13 and 4.0.0). Push the camera's ribbon in and fit the Wi-Fi antenna.
2. Open `firmware/camera_eye`. Choose board **XIAO_ESP32S3**, PSRAM **OPI PSRAM**, and USB Mode **Hardware CDC and JTAG**. Upload.
3. Open the Serial Monitor with line ending "New Line" and type `help`. It is set up in [the next section](#the-album), and takes no picture until all of that is done.

**The always-on board. Fit the LoRa antenna before you power the radio.**

1. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
2. Open `firmware/snapshot_camera`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## The album

The album is one Python file for a computer that is always on in your home. It needs Python 3.9 or newer and nothing else. Copy [`album/album.py`](album/album.py) to it.

1. **Choose your password**, at least 10 characters. There is none until you do, and the album does not start without it.
   ```sh
   python3 album.py password
   ```
2. **Let the camera in.** This prints a random key for it. Use small letters, digits and dashes for the name.
   ```sh
   python3 album.py add front-door
   ```
3. **Give the computer a fixed address** in your router, usually called "DHCP reservation" or "address reservation". Then start the album:
   ```sh
   python3 album.py run
   ```
4. **Set up the camera board** over USB, with your own values:
   ```
   wifi MyHomeWiFi
   password my Wi-Fi password
   album 192.168.1.20
   name front-door
   key <the 32 digits from step 2>
   photo
   ```
   `photo` takes a picture and says how it went. The camera needs 2.4 GHz Wi-Fi with WPA2 or WPA3, and does not use open networks.
5. On a phone or computer at home, open `http://192.168.1.20:8080/` and enter your password.

If the picture is upside down, type `turned 1`, and if left and right are swapped, `mirrored 1`.

Pictures are deleted after 14 days. `python3 album.py keep 7` changes that, and 0 keeps them for good. Keep them no longer than you need. To start the album with the computer, ask your system to run `python3 album.py run` at start-up, as your own user and not as an administrator.

**Do not open the album to the internet.** Do not forward a port to it in the router. It refuses addresses from outside, but that is a second hurdle and not a reason to try. To look at it from elsewhere, use a VPN into your home, which many routers offer.

## Assembly

First load both programs, set up the album and try everything on the table. **Finish all soldering before the battery goes into the case.** If the battery's plug has to be changed, cut and join one wire at a time, so that its two wires never touch.

**The solar case**

1. Hand-wired: cut the D0 pin and do its meter check, as the [wiring section](#wiring) says. Lead the six wires, about 25 cm long, down through the hole in the case base, one after the other, and **on through the hole in the bracket's shelf**. Mark their ends.
2. Thread the cable ties through the tray's slots. Tape the battery to the base with the heat switch touching it, unplugged. Screw the tray over them with three **M2.5 × 14 mm** screws.
3. Lay the boards on the tray and strap them down: the two joined boards on thin foam tape, or the circuit board on its 2.5 mm foam tape. The circuit board covers two of the tray's screws, so it comes after them.
4. Put a ring of silicone around the shelf's hole, and screw the case to the bracket from below with four **M2.5 × 12 mm** pan head screws. They will be hidden later.
5. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm countersunk screws and nuts. Bond in the panel, and seal its edge, the wire sleeve and the screws with silicone. Stick the LoRa antenna flat inside the hood's long wall.

**The camera front**

6. Clean the clear disc, and glue it into its seat from the inside with a thin ring of silicone. Let it dry for a day before you go on. Its fumes can cloud the lens.
7. Push the red light into its hole and the motion module into its tube until the dome shows outside, and fix both with a little silicone. Keep it off the dome.
8. Stick 1 mm foam tape on the cradle, lay the camera board on it **with the USB socket up and the lens to the front**, and hold it with a thin cable tie through the two slots. Leave the ribbon free. Stick the Wi-Fi antenna flat on the inside of a side wall.
9. Peel the film off the lens. Screw the cradle to the four posts with M2.5 × 8 mm screws. The lens sits about 1 mm behind the disc and must not touch it.
10. Hand-wired: fix the switch board to the bracket's back plate with foam tape, below the shelf. Connect the wires from the table and insulate every joint.

**On the wall**

11. **Check the battery's plus and minus with a meter before you plug it in**, on both halves of the plug. JST plugs are sold with either wire order, and a wrong one can destroy the board or make the battery dangerous. Then plug it in and close the hood with four M2.5 × 10 mm screws, because the two at the back cannot be reached on the wall.
12. Wait a minute, wave, and look for the red light and for a picture in the album.
13. With the front hanging open, fix the bracket with four 4 × 60 mm **pan head** screws through its back plate, into plugs in brick or concrete. Plaster alone does not count. A second pair of hands should hold the front.
14. Fold the wires in, away from the lens, and push the front up under the shelf. A thin line of silicone or foam along its top and back edges keeps rain out. Screw it on from below with four M2.5 × 14 mm screws, and leave the small hole in its bottom open, so that damp can get out.
15. Hang up your notice, and tell the people who may be seen.

## Where to put it

- **At your own gate or door, looking along your own path**, about 2 to 2.5 m up. It looks 15 degrees down. Take a test picture, and turn the camera until **no neighbour's door, window or garden and no street** is in it. It sees wide, about 85 degrees from side to side with some of the cameras and more with others.
- **People about 2 to 5 m away.** Closer they are cut off, and farther the motion module misses them.
- **With good home Wi-Fi.** Try it on the spot with your phone, on 2.4 GHz.
- **Sun on the panel** for a few hours a day, and not straight into the lens.
- **Not above a place where people sit or sleep, and never above a street.** It hangs on four screws.
- **On a flat wall only**, with screws. Straps on a pipe or pole were not tested.

## Settings and readings

Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The camera has its own card there. Give it a name in the card's settings.

| Setting | At first | What it does |
|---|---|---|
| **Take pictures** (`switch_on`) | 1 | 0 stops the pictures. The camera board then gets no power, and the camera only tells about motion |
| **Motion ends after** (`hold_min`) | 3 min | This long without movement and a visit is over |
| **Time between reports** (`period_s`) | 900 s | The report that it still works, when nothing happens |

A setting arrives with the camera's next report, so it can take up to 15 minutes. Check that `switched_on` has become 0 before you count on it, or cover the window.

| Reading | Meaning |
|---|---|
| `motion` | Something has moved within the last few minutes |
| `photos` | Pictures that reached the album since the battery was plugged in |
| `switched_on` | Pictures are allowed |
| `sensor_fault` | Three pictures in a row did not reach the album. Look at the Wi-Fi, the album and the wires |
| `battery_mv`, `charging`, `battery_low` | Its battery |

**How many pictures.** At most three for one visit, 15 in a row, and after that one more for every half hour. In a busy place it therefore misses some, so that the battery lasts. The numbers are in [`config.h`](firmware/snapshot_camera/config.h).

To set it over USB, take the camera off the wall, unplug the battery and open the hood. Connect the always-on board and type `help` in the Serial Monitor.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there. Pictures still go only over your home Wi-Fi.

1. Connect the always-on board by USB and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"switch_on": 0}`. `{"link": "receiver"}` goes back to the home receiver.

LoRaWAN allows only a little sending a day, so in a busy place some reports come late. The pictures do not wait for them.

## Battery life

**These are estimates. Nothing has been measured.** Waiting uses about 4 to 5 mAh a day, and each picture about 0.35 mAh. With 20 pictures a day that makes about 12 mAh, so a 500 mAh cell would last **about a month without any sun**. A few hours of direct sun should refill several days' use. Slow Wi-Fi makes each picture cost more. Below 3.65 V the camera takes no more pictures and only tells about motion.

To charge by USB, take the camera off the wall, open the hood in a dry place and connect the **always-on board**, not the camera board. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

## Privacy and security

What protects the pictures:

- The camera sends only to an address inside a home network, and only after the album has proved with this camera's key that it is the right one. The album takes only pictures that carry the camera's proof, and every proof works once.
- The album stores your password only as a slow hash, stops after five wrong tries for a while, and serves no computer outside the home network.
- LoRa carries no picture. Readings to the home receiver are signed but not encrypted, so somebody in range could learn that something moves at your gate. LoRaWAN encrypts them.

What does not, and you should know:

- **Between the camera, the album and your browser, the pictures and your password are not encrypted beyond your Wi-Fi's own encryption.** Somebody who is in your Wi-Fi and knows how could read along. Use a strong Wi-Fi password that you share with few people, give guests a guest network, and use a password for the album that you use nowhere else.
- **A stolen camera holds your Wi-Fi password and its key.** If one is taken, change the Wi-Fi password and run `python3 album.py remove front-door`. There are no pictures in it. Type `forget` before you give one away.
- **Whoever can use the album's computer can see the pictures**, because they lie there as normal files. Lock that computer, and encrypt its disk if you can.
- **A light can be broken or covered**, so it is not a proof. Look at it now and then: with every picture it must come on.
- Someone with tools can rebuild any device. The light is safe from our program and from a changed program, and not from a changed wire.

## Limits and cautions

- **Not an alarm or a security system.** It misses people who pass quickly, when it is hot and dark clothes are as warm as the wall behind, and when the Wi-Fi is down. A missed picture is not sent later.
- **It needs light.** There is no lamp for the night. With a porch light the pictures may be good enough, and without one they are dark.
- **It does not look during the first minute** after the battery is plugged in, and for five seconds after each radio message.
- **Strength is only a calculation.** We checked the bracket on a computer, on four wall screws at 60 °C, for a typical ASA print with 6 walls and 50% infill. With 100 N (about 10 kg) on the case for a moment the factors were 6.8 pushed down, 2.5 pulled off the wall and 2.3 pushed sideways, and 9 under its own weight for 10 years. We want at least 2. A poorly bonded print could break at about 70% of that push. The screws, the plugs, the camera front, the wall and shaking were not checked, and it is no physical test.
- **Battery.** Do not use a swollen, dented or unprotected cell.
- **Water.** It is meant to shed rain but is not sealed against a hose or standing water. If mist shows behind the window, open it and dry it.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band, and Wi-Fi uses 2.4 GHz. Other countries have other rules.

## Packaging

![The open box from above, with the snapshot camera and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 195 x 165 x 160 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- Everything on real boards: the switch, the camera's start, the time to a picture, and the Wi-Fi range from inside the housing.
- Battery life, with the real currents of both boards, in the monsoon and at the end of a hot day.
- The view, the fit of the window, and reflections of the red light in it.
- Rain, dust, heat and mist, and the bracket with real loads.
- The circuit board, with an oscilloscope on the camera's supply when Wi-Fi starts.

**Improve**

- **Encrypt pictures all the way**, with TLS and a certificate that is made for each album, and encrypt the home LoRa link.
- **Protect a stolen camera** with the ESP32-S3's flash encryption and secure boot, and signed updates over the air.
- **Watch the light.** Measure its current in hardware, and cut the camera's power when it does not light.
- Add a mechanical shutter, and a switch at the door for "no pictures now".
- Add areas of the view that are blacked out before a picture is saved, so that a neighbour's door never is.
- One circuit board with its own certified radio modules, a camera with a stated part number, and a wake-up signal from the motion part in place of looking five times a second.
- A lamp for the night. If it is infrared, keep the red light too.
- An app for setting up by QR code, in place of USB, with a password and key of its own for every unit.
- A penetration test by an outside laboratory.

**Standards and approvals to look at** (a starting point, not legal advice: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| Personal data | India's Digital Personal Data Protection Act, 2023 and its rules, GDPR in Europe, and local rules on cameras, notices and sound |
| Security cameras in India | The government's essential requirements for CCTV and BIS registration under IS 13252 or IS/IEC 62368-1. Ask whether they cover this product |
| Connected products | ETSI EN 303 645, the EU Cyber Resilience Act, LoRaWAN certification by the LoRa Alliance |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 and EN 300 328 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Electrical safety and EMC | IEC 62368-1, EN 301 489 |
| Water and dust | IEC 60529 (IP rating) |
| Materials and waste | RoHS, India's e-waste and battery waste rules |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/snapshot_camera`](firmware/snapshot_camera) | The always-on board's program. `photo_plan.h` decides when a picture is due and `camera_switch.h` gives the camera power. `motion_watch.h` comes from the motion sensor. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`firmware/camera_eye`](firmware/camera_eye) | The camera board's program. `album_link.h` explains how camera and album prove who they are |
| [`album`](album) | The album for your computer |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too. The 3D models of standard parts on the circuit board come from KiCad's library (CC BY-SA 4.0 with an exception for designs).
