# River Level Sensor

A small solar unit that you can print and build yourself. It hangs from a bridge or a pole arm over a river, a canal or a drain. It measures the distance down to the water with ultrasound, and works out **the level, how fast the water rises, and when it stands too high**. It sends by LoRa to a [receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).
>
> Have someone qualified check the mounting before you use it.

**Who it is for:** irrigation and water departments, municipalities, farms and canal users, hydropower and water works, fish farms, researchers, schools and universities. It suits open water with a bridge, a jetty or a pole beside it.

> [!WARNING]
> **What it must not be used for**
> - **It is not a flood warning service.** Reports take minutes, can get lost, and stop when the battery is empty or the unit is washed away. Never let anybody's safety depend on it. Follow the official warnings of your authorities.
> - **Closed sewer chambers, manholes and tanks.** Sewage gas can explode, and it can kill whoever climbs in. The unit is not made for explosive areas.
> - **Protecting people or machines.** Never use it as an emergency stop, as machine protection, to run gates or pumps by itself, or in place of a certified alarm.

**Ask the owner of the bridge first, in writing.** Bridges belong to road, rail or water authorities, and nothing may be fixed to them without permission.

## What it does

- **Measures the distance to the water every 5 minutes,** from 0.3 to 7.5 m, without touching it.
- **Gives the level in percent** between a lowest and a highest water that you set.
- **Works out how fast the water rises,** in millimetres an hour, over the last half hour.
- **Warns when the water stands too high or rises too fast,** after three looks that agree. Then it looks every 2 minutes.
- **Says so when it cannot see the water,** instead of showing a wrong level. A warning that is on stays on.
- **Runs on sunlight.** A small panel on top charges a 500 mAh battery inside.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

```mermaid
flowchart LR
  W[Water] -- ultrasound --> A[Solar unit on a bridge or pole arm]
  A -- LoRa --> R[Receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

## Contents

[How it fits together](#how-it-fits-together) · [How it works](#how-it-works) · [Ultrasonic or radar?](#ultrasonic-or-radar) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Fitting it](#fitting-it) · [Setting it up](#setting-it-up) · [Check it](#check-it) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the river level sensor: the solar case stands on a printed arm head, the ultrasonic sensor hangs below it, and a square steel tube leads to the bridge](docs/images/cutaway.png)

![Exploded view of the river level sensor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model, with the steel tube shown short. They show the [circuit board](#circuit-board); a hand-wired unit has the two radio boards stacked and loose parts instead. Small details on the bought parts are simplified, and yours may look different.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

## How it works

The sensor sends a click of ultrasound down and waits for its echo. Each look goes like this:

1. **Two transistors switch the sensor on** for at most 5 seconds. The rest of the time it uses no power.
2. **The program throws the first two readings away and takes the middle one of the next eleven.** With fewer than five, or when they disagree by more than 200 mm, the look counts as "no echo".
3. **It works out the speed** from the looks of the last half hour, as the middle one of the slopes between every two of them. So a boat or a floating branch hardly changes it. It needs four looks over a quarter of an hour first.
4. **It judges.** The water is high when it is nearer than `high_water_mm`, or when it rises faster than `high_rise_mmh`. Three looks in a row have to agree, and it repeats a changed one after 30 seconds. The warning ends when the water is 50 mm below the limit again and rises more slowly.

In our computer test a river that suddenly rises by 600 mm an hour was reported after 16 minutes.

**Near the sensor it is blind.** Closer than about 280 mm it gets no useful echo. That can happen in a flood, so losing the echo never ends a warning.

## Ultrasonic or radar?

We compared both and chose ultrasonic.

| | Ultrasonic, DYP-A01ANYUB (this design) | Radar, for example DFRobot SEN0676, 80 GHz |
|---|---|---|
| Range | 0.28 to 7.5 m | 0.15 to 40 m |
| Accuracy, as stated | About 1 cm or 1% | About 5 mm |
| Air temperature | Changes the reading by about 0.17% for each °C. The sensor corrects it with a thermometer of its own | Hardly matters |
| Beam | Wide: sellers quote 40° to 70° | Narrow, about 6° with its lens |
| Price | About ₹2,100 in India | About $59 abroad. We found no Indian seller |
| Radio rules in India | None | **Unclear.** The licence exemptions for 76 to 81 GHz that we found are for vehicle radars |

A radar is the better choice for a high bridge or a professional gauge, once its approval is settled. The case and the program could stay much the same.

**Other sensors with the same signal** work with this program after a change of the two limits in [`config.h`](firmware/river_level/config.h): A02YYUW (0.03 to 4.5 m), DYP-A07 (0.25 to 8 m, narrower beam) and DYP-A16 (0.5 to 15 m). Set `SENSOR_KIND` to 1 for a MaxBotix HRXL-MaxSonar with TTL output, such as the MB7389, which river researchers use. None of them fits the hole of our arm head without changing it, and we have tried none.

## Parts and cost

About **₹5,200** in all. Prices are before delivery, seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **4,105** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| Ultrasonic sensor DYP-A01ANYUB-V2.0 **with horn and UART output** ([Evelta](https://evelta.com/a01a-ip67-waterproof-ultrasonic-precision-rangefinder-28-750cm/)), the same as DFRobot's A01NYUB (SEN0313). We could not confirm the stock | 1 | 2,092 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| SS8550 transistor ([Quartz Components](https://quartzcomponents.com/collections/newest-products/products/ss8550-pnp-transistor-1-5a)) | 1 | 3 |
| BC547 transistor | 1 | 2 (est.) |
| Resistors 4.7 kΩ, 10 kΩ (4), 47 kΩ, 100 kΩ; capacitor 100 µF, 6.3 V or more | | 13 (est.) |
| JST XH plug with 4 pins and wires, for the sensor | 1 | 20 (est.) |
| **Arm and fixing** | | **605 (est.)** |
| Square steel tube, galvanised, 25 × 25 × 2 mm, 1.5 m | 1 | 200 |
| Two U-bolts or pipe clamps, outdoor grade, to suit the railing or pole | 2 | 200 |
| M6 × 65 mm hex bolts, stainless, with two wide washers (18 mm) and a locking nut each | 2 | 65 |
| Steel wire rope, stainless, 2 mm, 2 m, with four clamps | 1 | 120 |
| Plastic plugs for the tube's ends | 2 | 20 |
| **Printing and assembly** | | **500 (est.)** |
| ASA filament, about 200 g; small screws as below; neutral-cure silicone, foam tape and soft foam that do not conduct, insulating tape, thin wire, heat-shrink | | 500 |

**Screws**, all stainless steel:

| Screw | Qty | For |
|---|---|---|
| **M2.5 × 14 mm** pan head | 3 | Tray to base. Do not use 10 mm here: they barely grip, and the boards could shift onto the battery |
| M2.5 × 10 mm pan head | 4 | Hood |
| M2.5 × 12 mm countersunk, with plain nuts | 4 | Sunshade to hood |
| M2.5 × 14 mm pan head | 4 | Arm head to base, from below. Longer ones can come through beside the battery |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [The 3MF file](hardware/printed_parts_plates.3mf) holds everything but the fit gauge, with the settings below. [The STEP file](hardware/river_level.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Walls, infill | |
|---|---|---|---|
| `fit_gauge` | 1 | 3, 30% | **Print this first.** It has the same hole and nut pocket as the arm head. Try your sensor and its nut in it |
| `arm_head` | 1 | **6, 50%** | Carries the case, the sensor and the arm. Prints upside down |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors. This base has an 8.5 mm cable hole, so do not take one from another sensor |
| `hood` | 1 | 4, 20% | |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

Use a 0.4 mm nozzle, 0.2 mm layers and ASA, which stands the sun. Do not print the arm head with fewer walls or less infill, and do not use one whose layers come apart. The pocket's floor bridges a short gap: clean out any loose threads.

We took the sensor's sizes from somebody else's 3D model, because the maker's drawing did not open for us: a thread of 29.2 mm and an 8-sided nut of 33 mm. If yours does not fit the gauge, change `thread_d` and `nut_across` in [`arm_head.part.txt`](hardware/source/arm_head.part.txt), or the STEP file.

## Wiring

There are two ways to build it: wire it by hand as shown here, or use the [circuit board](#circuit-board). The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

### First cut the D0 pin

Do this **before you join the XIAO and the radio board**. By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. This sensor does not use D0, but cutting it is one habit for all our sensors, and it can do no harm.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead.
2. Solder the battery socket's lead to the BAT pads under the XIAO, because the radio board will cover them.
3. Join the two boards. With no battery and no USB, measure between the XIAO's D0 and 3V3. **The meter must not show about 10 kΩ.** If it does, the pin still touches.

### Connections

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end |
| Heat switch, second leg | 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery +, through the plug | XIAO BAT+ pad, and SS8550 emitter (E) |
| Battery −, through the plug | XIAO BAT− pad |
| 10 kΩ | Between SS8550 base (B) and emitter |
| SS8550 base | 4.7 kΩ, then BC547 collector (C) |
| SS8550 collector (C) | Sensor's V+ (red), and + of the 100 µF capacitor |
| 100 µF capacitor − | GND |
| D6 | 10 kΩ, then BC547 base (B) |
| 100 kΩ | Between BC547 base and GND |
| BC547 emitter (E) | GND |
| Sensor's GND (black) | GND |
| Sensor's TX (white) | 10 kΩ, then D7 |
| 47 kΩ | Between D7 and GND |
| Sensor's RX (yellow) | 10 kΩ, then the sensor's V+. That asks it for its steadier readings |

The sensor needs at least 3.3 V, so it gets the battery's 3.4 to 4.2 V and not the XIAO's 3.3 V. The 10 kΩ and 47 kΩ bring its signal down to what the XIAO may get.

> [!CAUTION]
> **Take the sensor's supply from the battery's + through the transistor, never from 5V,** and do not leave out the two resistors at D7. Check the wire colours against the sheet of your sensor, and the transistors' legs against theirs: makers differ. Cover every joint with heat-shrink. A short at the battery can start a fire.

The radio board uses D1 to D5 and D8 to D10, so leave those free.

## Circuit board

The pictures of the board are [further up, beside the other pictures of the product](#how-it-fits-together).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it. This is version 0.1.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/river_level_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the hand wiring**

- The D0 pin does not have to be cut, because D0 is not joined to the LoRa board here.
- A transistor (AO3401A) is meant to keep a reversed battery away from the XIAO. Still check the polarity with a meter.
- Two flat 47 µF capacitors take the place of the 100 µF one.
- The battery, panel, heat switch and sensor have plugs of their own size or number of pins.

**Files**, all in [`hardware/pcb`](hardware/pcb):

| File | For |
|---|---|
| `river_level.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Editing in KiCad 9 |
| [`fabrication/river_level_gerbers.zip`](hardware/pcb/fabrication/river_level_gerbers.zip) | The board maker |
| [`river_level_parts_list.csv`](hardware/pcb/fabrication/river_level_parts_list.csv), [`river_level_placement.csv`](hardware/pcb/fabrication/river_level_placement.csv) | Assembly. Whoever orders fills in the shop's part numbers and looks at each part's direction in the maker's preview |
| [`river_level_schematic.pdf`](hardware/pcb/fabrication/river_level_schematic.pdf), [`river_level_assembly_drawing.pdf`](hardware/pcb/fabrication/river_level_assembly_drawing.pdf) | Reviewing and building |
| `river_level.step` | The board in 3D |
| `board.py`, `fit.json` | How the board was made and checked against the case |

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The maker can fit the small parts. The plugs and the two radio boards are soldered by hand.

**Plugs:**

| Plug | Type | For |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | The battery. Its + and − are printed beside it |
| J2 SOLAR | JST XH, 2 pins | The panel |
| J3 HEAT SW | JST XH, 3 pins | The heat switch, on the two outer pins |
| J4 SENSOR | JST XH, 4 pins | From left to right as printed: **V+ red, G black, RX yellow, TX white** |

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the four sockets.
2. **Try the sensor's switch before the radio boards go on.** Feed the battery socket from a bench supply at 3.7 V, limited to 0.2 A, plus to +. Between J4's **V+** and **G** there should be next to nothing. Join the hole of the XIAO's D6 pin to the supply's + for a moment: now there should be about 3.6 V. Then take the supply off.
3. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
4. Solder two 1 × 7 pin rows for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
5. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
6. Power it by USB first, without the battery, and load the program. Then unplug the USB, check the battery's polarity with a meter, and plug the battery in. **Without a battery the sensor gets little or no power,** so it reports a fault until then.

**In the case:** use no screws for the board, because the battery is right below.

1. **Cut every pin under the board to 2 mm or less.** Put insulating tape over the heads of the tray's three steel screws. Two of them lie right under the board, and a long pin that touches one could cause a short.
2. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. The wires come up through the opening in the corner that the board leaves free.
3. Stick a pad of soft foam that does not conduct, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board. It goes between the two rows of pin tips, at the end away from the button. In our 3D model the gap from there to the hood's roof is 5.7 mm. Measure yours, and take foam that is 1 to 1.5 mm thicker than your gap.
4. Close the hood. It should touch the pad lightly and so keep the board down. If you have to press the hood to close it, the pad is too thick.

**Not confirmed from a maker's drawing:** the height of the LoRa board's sockets (we took 8.5 mm), the thickness of both radio boards (1.2 mm), and the order of the SS8550's legs (1 B, 2 E, 3 C). Compare them with your parts before you order.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **On a hand-wired unit, cut the [D0 pin](#first-cut-the-d0-pin) before you join the boards. Always fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/river_level`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Assembly

On a hand-wired unit, first [cut the D0 pin](#first-cut-the-d0-pin). Load the firmware. **Do all of this on a table, not at the river.** Finish all soldering before the battery goes into the case. If the battery's plug is the wrong way round for yours, change it **one wire at a time**, so that the two bare ends can never touch.

**The arm**

1. Push the arm head onto the end of the tube until it meets the wall. Mark both holes on both sides, take it off, and drill 6.5 mm from each side. Wear glasses, clamp the tube, and file the edges. Paint the bare steel with zinc paint.

**The sensor and the case**

2. Lay the sensor's nut in its pocket. Put the sensor's cable up through the hole and turn the sensor into the nut from below, hand tight. Its thread must stay below the top of the plate.
3. The sensor's own plug is too big for the hole in the base. Cut it off, and lead the cable up through the base and the tray's corner opening. Fit the 4-pin XH plug, or solder the wires on a hand-wired unit. Cover each joint on its own.
4. Screw the base to the arm head from below with four **M2.5 × 14 mm** screws, snug and no further. Put a bead of silicone round the pocket first, so that rain does not creep in.
5. Tape the battery to the base with the heat switch touching it. Screw the tray over them with **three M2.5 × 14 mm** screws. No wire may be pinched, or lie across the battery.
6. Lay the circuit board on the tray [as described above](#circuit-board). For a hand-wired unit, lay the radio stack on 2.5 mm foam tape that does not conduct, and stick a pad of soft foam on it, 1 to 1.5 mm thicker than the gap to the hood's roof and clear of the sunshade's nuts. Do not put cable ties round the tray.
7. Stick the LoRa antenna flat inside the hood's long wall, away from the steel tube.
8. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm screws and nuts. Bond in the panel, and seal its edge, the wire sleeve and the screws with neutral-cure silicone. Let it dry for a day.
9. Check the battery's + and − with a meter, plug it in, and close the hood with four M2.5 × 10 mm screws.
10. Bolt the arm head to the tube with the two M6 bolts, a washer on each side. Tighten until the washers no longer turn, and stop there: more can crush the print. Plug the tube's ends.
11. [Set it up](#setting-it-up) and [check it](#check-it) now, before it goes outside.

## Fitting it

> [!CAUTION]
> **Water and traffic kill.** Work with the owner's permission, at low water, and never alone or in rain, wind or a thunderstorm. Do not climb over a railing or lean out over the water: put the finished arm out from behind the railing. Wear a high-visibility vest, and a life jacket near the edge. On a road bridge the owner has to secure the traffic. Keep the steel tube well away from overhead wires, and never drill into a bridge.

**Choose the place**

- **Above the highest flood you know of.** The unit is not made to go under water. A LiPo battery that has been under water can catch fire later, so do not charge or open such a unit.
- **The highest water has to stay more than 0.3 m below the sensor,** and the lowest less than 7.5 m. For steady readings we would stay below 5 m.
- **Nothing else in its beam.** Taking the beam as 40° wide, it covers a circle of about 0.7 m across for each metre down. At 4 m that is nearly 3 m across. Some sellers quote more. Keep it clear of piers, banks, pipes, bushes and wires. Where that is not possible, take a sensor with a narrower beam.
- **Calm water.** Stay away from weirs, foam and waves behind piers.
- **Sun on the panel,** and no place where the arm hangs over boats, a path or people.
- **At the downstream side,** where driftwood hits it less.

**Put it up**

1. **Tie the steel wire first.** Lead it through the 5 mm hole at the end of the arm head and fix its other end to the bridge itself, not to the arm. Leave as little slack as you can. It is there to catch the unit, and not to lift or hold up the arm.
2. Hold the arm behind the railing and push it out. Fix the tube with **two clamps at least 300 mm apart**, or as far as the railing allows. One clamp alone lets it turn.
3. Let the arm reach out only as far as it must, at most 1.5 m. A longer arm swings in the wind.
4. **Level it both ways with a spirit level,** on the arm and across it. The sensor has to point straight down: a tilt of 5° already sends much of the echo away.
5. Look at the clamps again after a week and after every storm.

On a pole beside the water, use the same two clamps on an upright pole that stands firmly, with a bracket for the arm.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) with its **current firmware**: versions from before 26 December 2026 do not know this product. The sensor gets its own card on the receiver's web page.
2. Open the card's settings, give it a name, and set these. **All distances go from the sensor down to the water, so a smaller number means higher water.**

| Setting | At first | What it does |
|---|---|---|
| `empty_mm` | 5000 | Distance to the lowest water: level 0% |
| `full_mm` | 1000 | Distance to the highest water: level 100% |
| `high_water_mm` | 1500 | Warn when the water is nearer than this. Keep it above 400: closer in, the sensor may be blind before it can warn |
| `high_rise_mmh` | 300 | Warn when the water rises faster than this many mm an hour. Below about 200 a warm morning or waves can cause false warnings. 100000 switches it off |
| `period_s` | 900 | Seconds between reports. Warnings come sooner |

It reports:

| Name | Meaning |
|---|---|
| `level_percent` | The level between your two limits |
| `distance_mm` | From the sensor to the water |
| `rising_mmh` | How fast the water rises. Negative when it falls. Left out for the first 15 minutes |
| `water_high` | "Water is rising" on the receiver: the water is too high or rises too fast |
| `sensor_fault` | Three looks without a usable echo. Level, distance and speed are left out. If `water_high` was on, it stays on, because the water may stand right under the sensor |
| `temperature_c` | Inside the case. In the sun that is not the air's temperature |
| `battery_mv`, `charging`, `battery_low` | Its battery |

If `sensor_fault` and `water_high` come together, **somebody has to look, from a safe place**.

### Settings over USB

Connect the sensor by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set high_water_mm 2000`. Close the Serial Monitor and the sensor starts again with them. After 15 minutes it starts again by itself. Settings that were answered with OK are kept.

## Check it

1. **On the table,** point it at a flat wall 1, 2 and 4 m away and compare `distance_mm` with a tape measure. That also shows from where on the sensor it counts. Restart it after each move, or wait 5 minutes.
2. **Try a warning.** Set `high_water_mm` above the present distance. After about a minute and a half to seven minutes `water_high` should be yes. Set it back.
3. **Try the fault.** Lay it face down on a thick cushion. After three looks, so within about 15 minutes, `sensor_fault` should be yes.
4. **On site, compare with a staff gauge,** or with a weighted tape from the bridge, at low water and again after rain. Write down the difference and correct `empty_mm` and `full_mm` by it.
5. **Watch it for a week** before you trust it. A distance that never changes is probably a pier or the bank.
6. **Every three months and after each flood,** look at the clamps, the wire, the bolts and the print, wipe spider webs and dirt out of the sensor's horn, and look for nests. Replace an arm head that has cracked, bent or turned chalky.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings-over-usb) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The sensor takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 30}` | `00 01 90 1C` | Minutes between reports, 1 to 720 |
| `{"empty_mm": 6000}` | `00 02 E0 5D` | The lowest water is 6 m below the sensor |
| `{"full_mm": 1200}` | `00 03 E0 12` | The highest is 1.2 m below it |
| `{"high_water_mm": 2000}` | `00 52 A0 1F` | Warn when the water is nearer than 2 m |
| `{"high_rise_mmh": 500}` | `00 53 E8 07` | Warn above 500 mm an hour |
| `{"link": "receiver"}` | `02` | Go back to the receiver |

The sensor keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked.

## Battery life

**These are estimates. Nothing has been measured.** They are for a 500 mAh cell **without any sun**, reporting every 15 minutes to the receiver.

| | Uses a day, about | Lasts, about |
|---|---|---|
| Normal water, a look every 5 minutes | 9 mAh | 6 weeks |
| High water, a look every 2 minutes | 20 mAh | 3 weeks |

In direct sun the panel should refill a normal day's use within about an hour. In deep shade it may not keep up, so look at `battery_mv` in the first weeks. LoRaWAN over a long distance uses more.

Below 3.55 V it reports only once an hour, but still sends warnings. Below 3.3 V it leaves the sensor off, **sends nothing and gives no warnings** until the sun has charged it. So look into it when the receiver has not heard from it for a while. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

If the program hangs, a watchdog in the chip restarts it within 15 minutes.

## Limits and cautions

- **Not a flood warning service or a safety device:** see [the top of this page](#river-level-sensor).
- **Accuracy.** The maker states about 1 cm or 1%, so 4 cm at 4 m. Waves, wind, rain, foam, floating leaves and warm air under a hot bridge add to it. If the sensor's thermometer is 10 °C off, 5 m read about 90 mm wrong.
- **A false rise.** Air that warms up quickly in the morning can look like water that rises by about 30 mm an hour. That is why the limit should not be too small.
- **Slow.** A sudden wave between two looks passes unseen. A flash flood can arrive before the first warning.
- **The first minutes after a restart** it does not know the speed.
- **Rain and submersion.** The case sheds rain but is not sealed, and no test for its rating was made. The bought sensor is sold as IP67.
- **Lightning** near a bridge can destroy it. There is no surge protection for the short cable inside.
- **Strength is only simulated,** for the arm head printed in ASA at 60 °C with the settings above. Our goal was an estimated margin of 2. A brief push or pull of 100 N (about 10 kg) at the top of the case gave 4.0 upwards, 2.5 along the arm, **2.4 sideways** and more than 10 downwards. Ten years of its own weight gave more than 10, and a brief tug of 200 N on the wire hole along the arm 5.7. **Pulled up by the wire with 200 N, it gave only about 1.2, which is below our goal: never lift the arm by the wire.** No print was tested, and one with badly bonded layers can break at about a third of what a good one holds. The screws, bolts, tube, clamps, the bridge, wind that shakes it for years, driftwood and the sensor's own thread were left out.
- **Theft and vandalism.** Put it where nobody reaches it easily.
- **Battery.** Do not use a swollen, dented, wet or unprotected cell.
- **Privacy.** Readings to the receiver are signed, so they cannot be forged without your key, but anybody in range can read them.
- **Radio rules.** The link to the receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the river level sensor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 250 x 205 x 105 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- The distance against a calibrated gauge, from 0.3 to 7.5 m, from 0 to 50 °C, in wind, rain and waves.
- A year on a real river beside an official gauge, with at least one flood.
- The arm head, printed, loaded until it breaks, shaken for weeks, and after a year in the sun.
- Rain, a hot day, battery life in shade, and radio range under a steel or concrete bridge.
- Which echo the sensor picks when a pier stands in its beam, and what it sends when it sees nothing.

**Improve**

- Use a radar with an approval for fixed level gauges, for higher bridges and steadier readings.
- Add a second way of measuring, such as a pressure probe, so that one sensor can check the other.
- Add a shaded air thermometer, a tilt sensor that notices a bent arm, and a rain gauge.
- Send reports more often in a flood, and by two radio ways at once.
- Use a metal arm head, a sealed case (IP67 or better), a pressure vent and spikes against birds.
- Make one board with its own certified radio module, in place of the carrier board and the two bought ones. Give every unit its own radio key at the factory.

**Standards and approvals to look at** (a starting point: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| Measuring water levels | ISO 4373 (devices), ISO 18365 (gauging stations), WMO-No. 168 and 1044 |
| Flood warnings | In India the Central Water Commission and the disaster management authorities |
| Radar, if you use one | The WPC wing's rules in India, EN 302 729 for level radars in Europe |
| Fixing to bridges | The owner's rules, IS 875 part 3 for wind loads |
| EMC and surges | IEC 61326-1, IEC 61000-4-5, EN 301 489 |
| Water and dust | IEC 60529 (IP rating) |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Materials and waste | RoHS, India's e-waste and battery waste rules |
| Connected products | ETSI EN 303 645, IEC 62443 for plants, LoRaWAN certification by the LoRa Alliance |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/river_level`](firmware/river_level) | The program. `river_level.ino` and `river_math.h` are about the river. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
