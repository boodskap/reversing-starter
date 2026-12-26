# Reversing Motor Starter

Runs a three-phase motor forward and backward from a web page, by LoRa radio, and stops it at both ends of its way. It suits a sluice gate with a screw, a greenhouse vent out of reach, or a fan that blows either way. An electrician builds the reversing panel from bought, rated parts. Our 24 V unit only works three bought relays in the panel's control circuit and never carries mains voltage. You can print and build the unit yourself.

![Cutaway of the unit on a wall above the reversing panel, with its battery, control board, direction board and three cables](docs/images/cutaway.png)

The main circuit board:

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

The small direction board:

![Top and bottom of the direction board](docs/images/direction_board.png)

![The direction board with its parts](docs/images/direction_board_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

> [!CAUTION]
> - **A motor that starts by itself can kill.** Only for motors where nobody can reach a moving part: guards closed, and a sign "This motor can start at any time without warning".
> - **Never for** gates, doors and shutters that people or vehicles pass, lifts, hoists, cranes, anything that hangs on a rope or chain, conveyors, mixers, presses, saws, or any machine that people reach into, and never in explosive areas.
> - **What it moves has to stay where it is without power.** A screw or a worm gear does that by itself. The motor alone does not.
> - **Take off the hand crank.** A sluice gate that can be wound by hand needs its isolator off and locked first. A remote start turns the crank with great force.
> - **A stop by radio is not an emergency stop.** Radio can fail. The red button, the emergency stop, the end switches and the isolator have to work without this unit, and do in the wiring below.
> - **Before anybody touches the motor or what it moves: isolator off, locked, and proved dead.** The selector on Off is not enough.
> - **The panel carries 415 V.** The work inside is for a licensed electrician.

## Who it is for

Farms, canal and water works, fish farms, greenhouses and factories, with a three-phase motor of **about 1 to 7.5 HP** that is started directly on the line and runs for minutes, not all day. Your electricity company says how big a motor you may start this way.

- **A sluice gate** with a self-locking screw or worm drive: forward opens it, backward closes it.
- **Greenhouse vents and screens** that nobody can reach.
- **A ventilation fan** that blows in or out. It needs no end switches. Not for fans that clear smoke in a fire.

Don't use it where a gate that does not move, or stops halfway, can flood people. For a motor that runs one way only, take the [three-phase starter](https://github.com/boodskap/motor-starter-three-phase).

## What it does

- **Forward, backward and stop from the [LoRa Receiver's](https://github.com/boodskap/lora-receiver) web page** on your Wi-Fi.
- **From anywhere through [Boodskap](https://boodskap.io)**, an IoT platform, if you [switch that on](https://github.com/boodskap/lora-receiver#from-boodskap-from-anywhere) for this motor on the receiver's page. It is off at first. A start has to say `forward` or `backward`. Orders over LoRaWAN are not possible yet.
- **Never both ways at once.** Two contactors in at the same moment would short two phases. Three things keep them apart: a mechanical lock between them, a contact of each in the other's circuit, and the program.
- **Waits before it turns round.** An order the other way while it runs only stops it. The page then says how long to wait, and you press again.
- **Stops at both ends by wire.** Each end switch opens the contactor's own circuit, so it works on Local too, and with our unit broken. A last switch behind each end opens everything.
- **Notices a motor that turns the wrong way,** a gate that does not leave its end, a contactor that comes in without being told, and a start relay that is stuck. It stops the motor for each of them, on Remote.
- **Notices a jam,** if you enter the motor's current. Then it stops when the motor takes more than twice that for a second.
- **Tells the truth about the motor.** "Running" and the direction come from the contactors' own contacts, never from the order.
- **Fails towards off.** The motor can run only while a "permit" relay is held. If the program hangs, the supply goes or a wire to that relay breaks, it lets go.
- **Stays off after a power cut** or a restart, until somebody starts it again.
- **Limits the page:** rest between starts, most starts in a day, longest run, and off when the receiver is not heard for 5 minutes.
- **Respects the red button.** After somebody pressed it, or the overload relay tripped, or one of the faults above, the page can't start the motor until somebody has turned the selector at the motor away from Remote and back.
- **Has a Local / Off / Remote selector at the motor.** On Local the two green buttons and the red one work by themselves, and the unit is out of the circuit.
- **Refuses strangers.** Each unit makes its own secret key. A recorded or delayed start order does nothing.

```mermaid
flowchart LR
  W[Receiver's web page] -- forward, backward, stop --> R[LoRa receiver]
  R -- LoRa --> U[Motor control unit, 24 V]
  U -- permit and two start relays --> S[Reversing panel, bought parts]
  S --> M[Motor]
  E[End switches] -- by wire --> S
  S -- both contactors, both ends, overload, phase relay, current --> U
```

## How it fits together

![Exploded view of the unit with every printed part and board named](docs/images/exploded.png)

The pictures are drawn from the 3D model. The panel stands for whatever the electrician builds. The boards are simplified, and the magnetic contacts, screws and most wires are not drawn. The case is 84 × 121 × 24 mm. Its words stand upright when it hangs with its cables downward.

## Parts and cost

About **₹5,600** for the unit and very roughly **₹20,000 to ₹31,000** for the panel's parts and the end switches, before delivery and work. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your units and sensors.

**The unit**

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Recom R-78HB5.0-0.5L converter, 9 to 72 V in, 5 V out (DigiKey India) | 1,423 |
| MCP23S17-E/SO port expander ([ElectronicsComp](https://www.electronicscomp.com/mcp23s17-e-so-microchip-i-o-expander-16-bit-serial-spi-18-v-55-v-soic-28-pins), ₹177 + GST) | 209 |
| All other small parts of the [parts list](hardware/pcb/fabrication/motor_control_unit_parts_list.csv), with the two screw terminals | 450 (est.) |
| Circuit board, four layers, your share of a small order | 350 (est.) |
| Small parts of the [direction board](hardware/direction-board/fabrication/direction_board_parts_list.csv): MCP3204-CI/SL converter (about ₹155 + GST at DigiKey India), three TLP291, AO3422, SMAJ28A, a 4-pole screw terminal at most 9 mm high, resistors | 390 (est.) |
| Direction board, two layers, your share of a small order | 100 (est.) |
| SCT-013-030 current clamp, 30 A / 1 V, only for the jam check ([ElectronicsComp](https://electronicscomp.com/sct-013-030-30a-non-invasive-ac-current-sensor-clamp-sensor), ₹375 + GST). **With a 1 V output**, never one with a mA or 5 A output | 443 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, **at most 50.5 mm long with that board** ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which nobody has made or tested yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Screws: 4 pan head M2 × 5 (board), 4 pan head M2.5 × 10 (cable bars), 3 pan head M2.5 × 8 (pack's cover), 4 countersunk M2.5 × 8 (lid), 4 pan head wall screws 4 mm thick, with plugs | 50 (est.) |
| About 100 g of PETG or ASA filament | 110 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**The reversing panel, bought and built by the electrician**

| Part | What to ask for | About ₹ |
|---|---|---|
| QS, isolator | three poles, for motors, with a handle that takes a padlock | 1,500 (est.) |
| Q1, motor breaker | three poles, set to the motor. With a breaker for wiring only, ask which type and size suits the motor's start | 2,500 (est.) |
| KM1 and KM2, **reversing contactor pair with a mechanical interlock** | from one maker, best built as a pair in the factory. At least 1.25 times the motor's nameplate current at 415 V, category **AC-4** for that current, because a stuck relay or button, or somebody in a hurry on Local, can turn it round while it still turns. Coils for the control voltage. Each needs one normally open contact that holds, and **one normally closed mirror contact** (it can't be closed while a main pole is welded) | 4,000 (est.) |
| Extra auxiliary contact on each contactor | normally open, for M and M2: rated for 24 V DC at 5 mA, **in a block of its own with nothing else on it**, with protective separation from the main contacts and from the 230 V holding and interlock contacts | 400 (est.) |
| F1, overload relay | range around the nameplate current, class 10, trips on a lost phase, **manual reset** | 1,500 (est.) |
| PH, phase relay | must see **a missing phase and a wrong phase order**. With two phases swapped, forward becomes backward, and **both end switches then guard the wrong end**. One normally open contact, closed while all is good, rated AC-15 for the contactor's coil. Such as the L&T SM301 ([mgckart](https://www.mgckart.in/products/lauritz-knudsen-sm301-single-phasing-preventor-415v-ma51bc)), if its data sheet confirms the phase order | 1,220 |
| Fuses | three small ones, or a three-pole breaker, for **the taps to PH**, right where they leave the main wires. PH's maker says how big. One **control fuse, 2 A at most**, also right at the main wires, like the breaker of the 24 V supply, and never bigger than the data sheets of all contacts in the control circuit allow | 600 (est.) |
| SQ1 and SQ2, end switches | one at each end, sealed (IP67 outdoors), each with **two normally closed contacts that open by force** ("positive opening", an arrow in a circle), such as Omron's D4DS types with 2NC. They have to stay pressed when the drive runs on a little | 1,400 (est.) |
| Two over-travel switches | one just behind each end switch, with one normally closed contact that opens by force. **Not needed on a fan** | 1,400 (est.) |
| Two green buttons, red button, emergency stop if needed | rated AC-15 for the contactor's coil. Label the green ones with what they do, such as OPEN and CLOSE. The red ones open the circuit by force | 700 (est.) |
| S1, selector | 22 mm, three positions that stay, left - 0 - right, with **four** normally open contact blocks: one that closes at the left, three at the right. Rated AC-15 for the contactor's coil. One of the three carries 24 V, so its circuit needs protective separation from the others. Label it LOCAL, OFF, REMOTE | 700 (est.) |
| K1, permit relay | 24 V DC coil of at most 40 mA, **two** changeover poles, contacts rated for the control voltage and the contactor's coil, **reinforced insulation (protective separation) between coil and contacts**, with socket | 500 (est.) |
| K2 and K5, start relays forward and backward | the same, one pole each | 1,000 (est.) |
| K3 "overload healthy", K4 "phases good", K6 and K7 "end not reached" | four of the same: **coil for the control voltage**, such as 230 V AC, reinforced insulation between coil and contacts, one changeover pole that also switches 24 V DC at 5 mA well (gold-plated or bifurcated contacts). A fan needs no K6 and K7 | 2,000 (est.) |
| 24 V DC supply | certified, isolated output (SELV), DIN rail, **0.3 to 1 A, never more**, such as Mean Well HDR-15-24 ([DigiKey India](https://www.digikey.in/en/products/filter/industrial-din-rail-power-supplies/1064), ₹1,110 before tax), with its own small breaker. Fed **between the isolator and the contactors, never from before the isolator**. **Its input is 230 V: one phase and neutral, or the control transformer, in front of PH's contact. Never two phases,** unless its data sheet allows 415 V. Its minus is not joined to earth | 1,310 |
| Control transformer to 230 V, with its fuses, one side joined to earth | only if the panel has no neutral, or if the contactor coils are for 415 V | 1,200 (est.) |
| Suppressor across each contactor's coil | the one that the contactor's maker sells for it, if it has none | 300 (est.) |
| **Twelve-core** cable, 0.14 mm² per core, 5.6 to 6.5 mm thick outside, such as LiYY 12 × 0.14, and a two-core cable for the 24 V supply | at most 10 m. The case grips 6 to 6.5 mm, so a thinner cable needs a layer of heat-shrink tube | 600 (est.) |
| Two-core lead for the clamp, at most 4.1 mm thick | at most 10 m. Inside the panel it runs beside 415 V wires, so it needs a sleeve made for that voltage | 100 (est.) |
| Earth-leakage protection, if the supply has none yet | type and trip current by the electrician and the local rules, above all near water | 3,000 (est.) |
| Panel box with earth bar, ducts and signs | metal or plastic, closed. Two contactors need a bigger one | 2,500 (est.) |

**How big for which motor?** The nameplate decides. As a rough guide at 415 V:

| Motor | Running current, about |
|---|---|
| 1 HP | 1.8 A |
| 2 HP | 3.5 A |
| 3 HP | 5 A |
| 5 HP | 7.5 to 8 A |
| 7.5 HP | 11 A |

At the start, a motor takes 6 to 8 times its running current for a moment. The breaker, the contactors and the cables have to stand that. Gate motors are often made for short runs only, such as 15 minutes (marked S2 on the plate). Set `max_run_min` and `most_starts` to suit.

**Do the contacts suit your contactors?** PH, F1's contact, the red buttons, S1, K1, K2, K5, both end switches and the interlock contacts all switch a contactor's coil. Compare the coil's pull-in and holding power (VA, in its data sheet) with each contact's rating **for AC-15**, not with its "10 A". If one is too small, it can weld. Use a small contactor between them if in doubt.

**No neutral, or contactor coils for 415 V?** Then the electrician adds a control transformer to 230 V. **Never feed the control circuit from two phases without one:** a single fault to earth could hold a contactor in. Ordinary plug-in relays end at 250 V and must not switch 415 V. **Join one side of the 230 V winding to earth: the side where all coils end.** The fuse and all contacts go into the other side. Without that, two faults to earth can bridge the red button or an end switch. With a supply from phase and neutral it is the same: no fuse and no contact in the neutral.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board, the battery cell and your cables before you print. If yours differ, change `contact_l`, `contact_w` and `cable_d` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). A cable that is too thin for the bar needs a layer of heat-shrink tube.

Use PETG or ASA and 0.2 mm layers. Do not use PLA, because the charger gets warm and the latch bends often. The files already lie the right way up. Nothing needs supports.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl` | 1 | **6** | **50%** |
| `lid.stl` | 1 | 4 | 30% |
| `pack_shell.stl` | 1 | 4 | 30% |
| `pack_cover.stl` | 1 | 4 | 60% |
| `cable_bar.stl` | 2 | 4 | 100% |

[`motor_control_unit_plate.3mf`](hardware/motor_control_unit_plate.3mf) holds the parts together, and [`motor_control_unit.step`](hardware/motor_control_unit.step) is for changing them in a CAD program.

**In a computer simulation** at 40 °C, a case printed like this and held by all four wall screws carried these brief loads:

| Load | How many times over |
|---|---|
| 60 N (6 kg) pull on the panel cable | 3.4 |
| 60 N pull on the supply cable | 4.9 |
| 50 N tug at either cable, away from the wall | 2.1 |
| 20 N pull on the lid | 11 |

These are estimates and not physical tests. The tug away from the wall is the weak one, so clip the cables to the wall close to the case. Print the battery pack first and try its latch, because its release was calculated and not tried.

## Wiring

![Wiring diagram: the 24 V side with both boards, the motor circuit with two contactors, and the control circuit for forward and backward](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf). Contact numbers are the usual ones. Follow those on your parts.

**Terminal PANEL on the main board, 24 V only**

| Terminal | Goes to | Closed or on means |
|---|---|---|
| 24 | **plus:** the A1 side of the coils of K1, K2 and K5, and one side of all contacts below and on PANEL 2. Both 24 terminals are the same. **Take it only from here.** The contacts numbered 24 on S1 and K1 carry mains | |
| P | coil of K1, A2 side | the motor may run |
| S | coil of K2, A2 side. A relay or socket with a diode or light works only this way round | start forward, for under a second |
| R | S1, a contact that closes on Remote | orders are allowed |
| M | contactor KM1, free normally open contact | the forward contactor is in |
| T | K3, normally open contact | overload relay healthy, control voltage there |
| V | K4, normally open contact. **Never bridge V to 24 in this product** | the phase relay finds all phases good |
| A, B | the clamp, on a lead of its own. Without a clamp, bridge A to B | |

**Terminal PANEL 2 on the direction board**

| Terminal | Goes to | Closed or on means |
|---|---|---|
| S2 | coil of K5, A2 side | start backward, for under a second |
| M2 | contactor KM2, free normally open contact | the backward contactor is in |
| E1 | K6, normally open contact | the **forward** end is not reached |
| E2 | K7, normally open contact | the **backward** end is not reached |

**A fan without ends:** no SQ1, SQ2, over-travel switches, K6 and K7. Join the two wires where each switch would be, and bridge E1 and E2 to the unit's own terminal 24.

**In the motor circuit** (415 V): isolator QS, breaker Q1, then the two contactors side by side, then one overload relay F1 and the motor. Behind KM2, L1 and L3 change places. That turns the motor the other way. PH looks at the three phases between Q1 and the contactors. Its three thin wires get their fuses right at the main wires. The clamp goes round one wire behind F1.

**In the control circuit** (230 V, one phase and neutral, or a control transformer), from its fuse:

1. Straight behind the fuse go the second contacts (21-22) of SQ1 and SQ2, with the coils of K6 and K7. So the unit knows the ends whatever else is open.
2. PH's contact comes first in the circuit of the contactors, with K4's coil behind it. Then F1's normally closed contact 95-96, with K3's coil behind it.
3. Then come both over-travel switches, the emergency stop, if there is one, and the red button. Every way to start lies behind them.
4. **S1 Local** leads straight to point X. **S1 Remote** (23-24) leads through pole 1 of K1 to the same point. Both green buttons and both holding contacts start from X.
5. **A second Remote contact of S1 (33-34), then pole 2 of K1,** leads to point Z. K2 and K5 start from Z, never from X. So a stuck start relay alone can't start the motor, and nothing of ours can on Local.
6. **Forward:** the green button, KM1's holding contact and K2 meet, and go through **KM2's mirror contact (21-22)** and SQ1's first contact (11-12) to KM1's coil.
7. **Backward:** the same with KM2's holding contact and K5, through **KM1's mirror contact** and SQ2, to KM2's coil.

### Why it is wired like this

- The interlock and the end switches sit right before each coil. No button, relay or program can get past them.
- An end switch stops one way only, so the motor can always leave the end again, on Local and on Remote.
- The over-travel switches open both ways. If one opens, an electrician has to look first, and then wind it back by hand with the isolator locked.
- Every contact that the unit reads, except those of the contactors, is closed when things are good. A broken wire to K6 or K7 looks like "end reached" and stops that way on Remote.
- The permit relay is held by two transistors in series. Each needs its input to change 500 times a second, which only a working program does. The relay should let go within about a second of a hang, by calculation.
- The start pulse comes 0.3 seconds after the permit. A contactor that comes in earlier shows that a start relay is stuck, and the unit takes the permit away. At an end this can't show the relay that leads there, because the end switch is open. It shows at the other end (see the next table).
- The battery feeds only the radio, so that a power cut is reported. It can't hold a relay.

## What can still go wrong

| What happens | What the design does |
|---|---|
| The unit loses power, hangs or restarts | K1 lets go and the motor stops where it is. It stays off |
| The unit's radio part stands still, while the rest works on | No order would get through any more, so K1 lets go within about a minute and the motor stops |
| The wire at P touches the supply's minus | It is like a stuck K1: **a stop by radio does nothing.** At S or S2, it is like a stuck K2 or K5. That is why the supply's minus must not be joined to earth, or a chafed wire on the panel's metal does the same |
| The receiver or the radio fails | The motor stops after `link_loss_min`, 5 minutes at first, or at its end |
| Somebody presses the red button and the page says Start | Refused until the selector was turned away from Remote and back. A press while the motor is off can't be seen, and **a press is forgotten if the power goes within 2 seconds of it.** So whoever presses it also turns the selector to Off |
| Power cut and return | Stays off. The unit reports the cut from its battery |
| Somebody orders the other way while it runs | It only stops. The other way is refused until it stood still for `reverse_pause_s` |
| **Somebody on Local presses the other green button while the motor still turns** | The interlock prevents a short, but nothing makes them wait. The motor is braked hard by the current, which can break a gear or a fan. Press red, wait for a standstill, then press. Where people won't, the electrician adds a time relay |
| **One contactor welds** | The mechanical lock and the mirror contact keep the other one out. **Nothing but the isolator or breaker stops the motor, and it runs past its end switch.** The over-travel switch can't stop it either, because it opens the same coil. The unit reports `not_obeyed`. It does that only after a stop from the page or by itself, with the selector left on Remote. If the motor runs on after the red button or on Off, no alarm comes. **Lock the isolator until the contactor has been changed: when it is switched on again, the motor runs at once.** For a gate that would break something, the electrician adds a third contactor in front that the over-travel switches open |
| **The end switch is stuck or was moved** | The motor runs on to the over-travel switch, which opens both ways |
| A wire to an end switch's contact 21-22, or to K6 or K7, breaks | On Remote that way stops and does not start again. The page shows that end as reached. With both, it shows `sensor_fault`. On Local the motor still runs that way, and the switch still stops it |
| A wire to an end switch's contact 11-12 breaks | The motor stops, as with the red button, and that way does not start again on Local or Remote. `at_end` stays 0, and a start ends in `not_obeyed` |
| The wire at R breaks, or makes contact badly | The motor stops. **The unit takes it for the selector on Off, so when the wire makes contact again, the page can start the motor after a red button without anybody there.** Turning the selector to Off, and not only pressing the red button, is what keeps it off |
| The 24 V wire to all the contacts breaks | The motor stops, and what was locked stays locked |
| The two end switches are swapped, or the motor turns the wrong way | **The motor runs past its end, and only the over-travel switch stops it.** On Remote, the unit stops it after 8 seconds if it did not leave its end, or when the end behind it opens again. Halfway between its ends it can't know. So step 9 of the fitting is the most important one |
| Two phases are swapped before the panel | PH does not close, and nothing starts. **Swapped behind PH, the unit can only notice it as above:** check the direction after every work on the motor's wires |
| A phase is lost | PH opens after its own delay, which can be seconds, and the motor stops. Behind the contactors only the overload relay sees it, and it is slow |
| The gate jams | The overload relay trips after some seconds. With a clamp and `motor_ma` set, the unit stops it about a second after the current doubles, but not in the first 3 seconds of a run, and only on Remote |
| The clamp's wire breaks | Reported as `sensor_fault`, if `motor_ma` is set. The motor runs on without the jam check |
| **A start relay (K2 or K5) sticks** | Usually the contactor comes in too early at the next start. The unit takes the permit away, reports `not_obeyed` and stays locked. **The motor can still move for up to about a second, and with the wrong relay stuck, the wrong way.** If the gate starts from the end that the stuck relay leads to, nothing shows until the other end: **there the motor is thrown round without a pause**, for up to about a second, and then it is locked and reported. On a running motor, a short tap on the red button is not enough: hold it for 2 seconds, and turn the selector to Off |
| A contactor's holding contact or a green button sticks | On Local, **the motor starts by itself** when the red button is let go, when the power or a phase comes back, or when somebody turns the selector to Local. **One stuck button also turns it round by itself, without a pause, when it reaches the other end.** With both stuck it goes to and fro until somebody stops it. On Remote the unit stops it within about a second and locks. The electrician tests for it (below) |
| **A control wire behind the red button touches a live wire** | **The motor can start by itself, and in the worst place only the isolator stops it.** The red button, the emergency stop, the overload relay, PH, the end switches and the selector may do nothing any more. Lock the isolator until the wire is repaired. **Lead all wires behind the red button apart from those that are always live.** The tests of the red button, when fitting and later, show it |
| **K1's contact sticks** | **A stop by radio does nothing, and the green buttons can start the motor on Remote.** The end switches, the red button, the selector and the isolator still work. The unit reports `not_obeyed` |
| **The Local contact of the selector is stuck closed** | **Neither the selector nor a stop by radio stops the motor, and the green buttons start it in every position.** The end switches, the red button and the isolator still work. The electrician tests for it (below) |
| PH's contact sticks | The motor may start with a phase missing, or the wrong way. Test PH every three months |
| Somebody holds the red button, or has latched the emergency stop, while the page says Start | Nothing starts. The unit reports `not_obeyed`, and refuses further starts until the selector was turned away from Remote and back |
| It stops halfway | `at_end` is 0 and `running` is 0. The page doesn't know how far it is open |

## Circuit boards

The pictures of the boards are [at the top of this page](#reversing-motor-starter).

This product needs both circuit boards. The first is the [motor control unit's board](hardware/pcb), the same in this whole family. The permit circuit is too important for a perfboard version, so we don't give one.

> [!IMPORTANT]
> These boards have been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review them before you order.

**Try the shapes on paper first.** Print the paper templates on A4 at 100 % ("Actual size"): [Motor control unit, 24 V only](hardware/pcb/fabrication/motor_control_unit_paper_template.pdf), [Direction board, 24 V only](hardware/direction-board/fabrication/direction_board_paper_template.pdf). Check the rulers, stick each page on card, cut it out and lay it where the board goes. They show the outline, the screw holes and the height, not the circuit.

| In [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| `motor_control_unit.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Changing the board in KiCad 9 |
| [`motor_control_unit_gerbers.zip`](hardware/pcb/fabrication/motor_control_unit_gerbers.zip) | The board maker. Order **4 layers**, 1.6 mm, lead-free finish |
| [`motor_control_unit_parts_list.csv`](hardware/pcb/fabrication/motor_control_unit_parts_list.csv), [`motor_control_unit_placement.csv`](hardware/pcb/fabrication/motor_control_unit_placement.csv) | Having the small parts fitted. Choose the shop's part numbers yourself, and check each part's direction in the maker's preview |
| [`motor_control_unit_schematic.pdf`](hardware/pcb/fabrication/motor_control_unit_schematic.pdf), [`motor_control_unit_assembly_drawing.pdf`](hardware/pcb/fabrication/motor_control_unit_assembly_drawing.pdf) | Building and reviewing. The drawing has every part's name. Some did not fit on the board itself |

**Assembly of the main board:**

1. Have the board maker solder the small parts, or do it yourself with the assembly drawing. Then solder the converter, the capacitor (mind its plus), the terminals and the plugs.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with these wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Never plug it straight onto the XIAO here. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, 5V and GND, and SUPPLY + and − are not joined.
5. Give it power from USB first, without the lithium cell and with nothing on the terminals. Load the program. Take USB off.
6. Solder the direction board on (below). Cut all soldered pins under the main board to 2 mm or less. Lay the board on the case's four posts and hold it with four **M2 × 5 mm** screws. Longer ones can come through the floor.
7. Check the pack's polarity with a meter, and plug it in.

The computer found no part of the board in the way in the case. The heights of the radio board's socket (8.5 mm) and pins are our estimates, and leave little room under the lid, so measure a kit before you order boards.

### Direction board

The main board has one start relay and one contactor's contact. This small board (21 × 38 mm) adds the second start relay and three more contacts, and sits on the pins marked EXTENSION. Its files are in [`hardware/direction-board`](hardware/direction-board): order it with **2 layers**, 1.6 mm, lead-free finish.

Do this before the main board goes into the case.

1. Fit the small parts, and then the terminal. Mind the direction of U1 to U4 and D1.
2. Solder a 2 × 4 pin header to EXTENSION on the main board, long pins up. Cut its ends under the main board to 2 mm or less.
3. **Cut every pin under the direction board to 1 mm or less.** Cut two of them level with the board before you solder them, and keep their solder flat: E1 and E2 of the terminal PANEL 2. They lie over the edge of a part of the main board that is only 0.4 mm away. Cover its whole underside with two layers of polyimide (Kapton) tape, and leave only the eight holes free. The permit circuit lies below it. A short there could hold the motor on.
4. Put the board on the eight pins, down on their plastic, with its terminal towards the PANEL terminal. It fits one way only: turned round, it hangs over the radio. Solder all eight and cut them short.
5. Check with a meter that 3V3 and GND are not joined, and that no pin of the direction board touches the main board.
6. Support the board from below with a finger or a piece of foam when you tighten its screws. Only the eight pins hold it.

## Loading the firmware

> [!WARNING]
> Never connect the XIAO to a computer while wires are on the terminals SUPPLY, PANEL or PANEL 2. For an update of a unit that is fitted, the electrician locks the isolator off, and undoes and insulates them. **Fit the antenna before you power the radio.**

1. In the Arduino IDE's Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/reversing_starter`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.
4. Open the Serial Monitor with line ending "New Line" and type `key`. It shows the unit's number and its own secret key. Write both down and keep the key to yourself: **whoever has it can start the motor.**

You don't change `LINK_KEY` for this product. It isn't used.

## Putting it together

Finish all the soldering before the LiPo cell goes in, and **never cut or solder on the board while the pack is plugged in.**

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening, and crimp the BATTERY plug on.
2. Keep the four wall screw holes free: two are beside the board, and two are under the pack. Lay the antenna flat along a side wall.
3. Wire the pack: first OUT+ and OUT− to the flat half of the contacts, and the cell last, red to B+ and black to B−. Keep the cell's bare wires apart all the time, do not solder onto the cell itself, and if its plug has to go, change **one wire at a time**.
4. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.

## Testing it on the table

**Do this before any electrician comes.** You need the 24 V supply, three 24 V relays as K1, K2 and K5, and seven switches from 24 to R, M, T, V, M2, E1 and E2. Feed all seven by **one** wire from 24, because one test takes it out. Join A to B. No mains. Add the unit to the receiver first, as in [Setting it up](#setting-it-up).

Start each test with R, T, V, E1 and E2 closed, M and M2 open. "Drop K1" means within about a second, because the permit circuit empties slowly on purpose. **Whenever K1 drops, open M or M2 within a second,** as a contactor would. "Unlock" means: with T and V closed, wait 3 seconds, open R for 2 seconds and close it. `not_obeyed` may stay on the page after that until the next start that is accepted. A new setting works only after the next report, up to a minute later.

**Two rules, or the tests prove nothing.** Press Start only when 10 seconds have gone since the last stop: before that, every unit refuses. And read the reason on the page: a locked unit says "It was stopped at the motor, or its protection tripped", and nothing else counts as a lock.

| Do this | It should |
|---|---|
| Press Start, forward | pull K1, then K2 for under a second, and never K5. If you don't close M within 5 seconds, K1 lets go, the page shows `not_obeyed`, and refuses until you unlock |
| Start forward again, and close M as soon as K2 pulls | keep K1. The page shows `running`, and `direction` 1 |
| Press Start, backward, while it runs | drop K1 and not pull K5. Open M. The page says that it has to wait |
| Press Start, backward, at once | refuse, for 10 seconds after M opened |
| Press it again after that, and close M2 when K5 pulls | pull K1, then K5, and never K2. `direction` shows -1 |
| Press Stop | drop K1. Open M2 |
| Run forward and open E1 | drop K1. `at_end` shows 1. Leave E1 open: forward is refused, and backward is accepted after the pause |
| Run backward with E1 still open, for 10 seconds | drop K1 after 8 seconds and show `not_obeyed`: it did not leave its end. Unlock |
| Run backward, close E1, and open it again after 3 seconds | drop K1 and show `not_obeyed`: it came back to where it started. Unlock, close E1 |
| Do the last three the other way round, with E2 | do the same. `at_end` shows -1 |
| Open E1 and E2 together, and press Start | refuse, and show `sensor_fault` |
| Run forward and close M2 as well | drop K1 and show `not_obeyed`. Unlock |
| Wire M to a free contact of K1 in place of its switch, so that it closes with K1, and start forward | drop K1 again before K2 pulls, and show `not_obeyed`: that is how a stuck start relay looks. Unlock and put the switch back |
| While it runs, open R or V, one at a time | drop K1 each time and stay off when you close it again. V shows as `supply_fault` |
| While it runs, open M **and leave it open** (the red button). In a second run, open T and right after it M (a trip) | drop K1, and refuse a start until you close T again and unlock |
| Lock it like that again. With M open, take out the one wire that feeds the switches for 5 seconds, and put it back (a loose 24 V wire) | still refuse a start for the same reason, until you unlock |
| Set `motor_ma` to 1000, and wait a minute. Take the bridge off A and B, and put the clamp on A and B, round one wire of a certified 230 V appliance of 700 to 2,000 W that is not opened or changed (use a bought line splitter), and switch it on while K1 is on | drop K1 within about 5 seconds and show `jammed`. Switch the appliance off, open M, and unlock. Then set `motor_ma` back and bridge A to B again |
| While it runs, pull the 24 V | drop K1, and report `mains_on` = 0 from the battery |
| While it runs, switch the receiver off | drop K1 after 4 to 5 minutes. Set `max_run_min` to 10 before this test, and back again |
| While it runs, press the XIAO's reset button | drop K1 within about a second, and stay off |

**If any of these fails, do not connect it to a motor.**

## Fitting it

**Choose the place first.** A dry wall in the shade within 10 m of the panel, below 40 °C, because of the lithium cell. Not inside a metal cabinet, because no radio gets out. Outdoors, put it in a bigger plastic box with a gasket.

1. The electrician opens the isolator, locks it and proves the starter dead. **The same comes before every later step that touches a motor wire, a mains wire or a bridge.**
2. Screw the case to the wall with **all four** screws, cables downward. Lay both cables in their grooves, and screw a cable bar down on each until it can't be pulled through. The clamp's thin lead comes in through the small hole between them. A cable tie through the tunnel under it holds it.
3. The electrician builds the panel as in the diagram, and sets F1 to the motor's nameplate current. Keep the 24 V wires apart from the mains wires, in their own sleeve or duct. **Earth the motor, the panel and the frame that the switches sit on.**
4. Check with the data sheets that mains and 24 V have protective separation inside each relay, selector block and auxiliary contact.
5. **Fit the end switches so that the drive stops before it hits anything.** It runs on a little after the switch. SQ1 is where "forward" ends, SQ2 where "backward" ends. An over-travel switch comes right behind each. A switch has to stay pressed as far as the drive can go.
6. Put up the warning sign, and take the hand crank off.
7. **Wind the drive by hand to the middle of its way,** and take the crank off again: at an end this test can't work. **Take the motor's wires off F1 and insulate their ends.** Then switch on. The panel is live now, so this is for the electrician alone. If the page shows `supply_fault` and nothing pulls, PH may see the wrong phase order, which is as likely as the right one in a new panel. **Never bridge PH.** Isolate, lock, prove dead, and swap two wires on the **outgoing** side of the isolator. Then try on Local, Off and Remote:
   - **Before each test of something that stops, a contactor has to be in.** On Remote, unlock in between: put back what you pressed, wait 3 seconds, turn the selector to Off for 5 seconds and back.
   - Both green buttons, the red button, F1's test button, the emergency stop, and both ways from the page. **Green must do nothing on Off, and nothing on Remote** while the page has not started the motor. If it does, the selector's Local contact or K1 is stuck.
   - Turning to Off has to open the contactor. On Local it has to stay open after the power was away, **and after you press red and let go, until a green button is pressed.**
   - **With KM1 in, press the other green button: KM2 must not move or hum, and a meter must show no voltage at its coil.** And the other way round. Voltage there means that the wired interlock is missing, even if the mechanical one holds.
   - **With KM1 in, press SQ1 by hand:** KM1 has to open. With KM2 in, the same with SQ2. Do it on Local and on Remote.
   - **On Local**, press each over-travel switch: whatever is in has to open, and neither green button may start anything.
   - **The last test needs a bridge from R to 24: a small switch on two insulated wires.** Isolate, lock and prove dead before you put it in, and again before you take it out. It goes into **the unit's own terminal PANEL**, never into the panel: the contacts numbered 24 there carry mains. Leave the selector on Local, close the bridge's switch and press Start on the page, forward: K1 pulls, then K2, and **no contactor may**. After about 5 seconds K1 lets go. Open the bridge's switch for 5 seconds, close it, wait 10 seconds, and do the same backward, with K5. **If the relays don't pull, the test doesn't count.**
8. **Test PH, still without the motor.** With the isolator off and locked, swap two of the wires that go to PH. Switch on: no contactor may pull, and the page shows `supply_fault`. Isolate, lock, prove dead, and put the wires back. Still isolated and locked, take one of PH's three fuses out, and switch on: again nothing may pull. Isolate, lock, prove dead, and put it back.
9. **Check the direction and the end switches together.** Isolate, lock, prove dead and connect the motor. The drive still has to be in the middle of its way, with the crank off. The electrician starts it for a moment on Local with one finger on the red button. If "forward" moves it backward, press red, **isolate, lock, prove dead**, and swap two of the motor's wires **behind F1**, never the wires of PH. Then **let it run forward, and have a second person press SQ1 by hand, with a stick and away from moving parts, long before the drive gets there.** It has to stop. **If it doesn't at once, press red**, isolate, and look for the fault. Do the same with "backward" and SQ2. If the wrong switch stops it, the switches are swapped. Only then let it run to each end by itself.
10. On Remote with the motor running, try the red button, the emergency stop and F1's test button, one after the other. Each has to stop it, and it has to stay off when you let go. After F1's test button the page has to show **`tripped`**. Each also locks the unit: put F1 back by hand if it was that, leave the selector on Off for 5 seconds, and turn it to Remote and start again before the next one: on a motor that is already off, the next test proves nothing.
11. Time the whole way. Set `max_run_min` to a little more than that.

**Every three months:** repeat steps 7 to 10 in this order. Step 9 comes before the first run to an end, because the motor's wires were off. Then stop the motor by the page, **isolate, lock and prove dead**, pull K1, K2 and K5 out of their sockets, and measure their contacts 11-14 and 21-24 with a meter. All have to be open. Do it all after every work on the wires too. The starts on Local count for `most_starts` as well, so raise it for the day if the page refuses.

**Everybody who uses it should know:** to stop it for good, hold the red button for 2 seconds and turn the selector to Off. To let the page start it again, leave the selector on Off for 5 seconds, and then turn it to Remote, with the panel's control voltage on and the overload relay reset. When you change from Remote to Local, wait a moment on Off. On Local, wait for a standstill before you press the other green button.

## Setting it up

1. Open the [receiver's](https://github.com/boodskap/lora-receiver) page. Use the receiver's program of 26 December 2026 or later. Under **Add a motor unit**, enter the unit's number and key. Do that at the receiver, and not over a network you share with others.
2. Give it a name that nobody can mistake and that says what forward does, such as "Canal gate 2, forward opens".
3. Fill in the settings.

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 60 | Time between reports. A change is told at once |
| `rest_s` | 10 | Least rest between a stop and the next start, in seconds |
| `reverse_pause_s` | 10 | Least time standing still before it turns the other way. **A big fan can take minutes to stop:** time it, and set it longer than that |
| `most_starts` | 30 | Most starts in 24 hours. The motor's maker says how many are allowed |
| `link_loss_min` | 5 | Off after this many minutes without the receiver. **At least 3 times `period_s`**, or it stops by itself with the receiver there. 0 keeps it running until its end or `max_run_min` |
| `proof_s` | 5 | The contactor has to follow within this time |
| `max_run_min` | 5 | The longest run, in minutes: a little more than the whole way takes. For a fan, as long as it should run |
| `motor_ma` | 0 | The current on the motor's plate in mA, for the jam check. 0 switches it off |

> [!CAUTION]
> **Orders from Boodskap start a motor that nobody is looking at.** Put the warning sign up first. Anybody who can use your Board can start the motor, so be careful whom you invite. The stop on a Board works only if you allowed it, and only while the internet does. The receiver's page takes no automatic rule for this motor, and the [wireless button](https://github.com/boodskap/motor-button) can only stop it, because neither says which way.

### What it reports

| Name | Meaning |
|---|---|
| `running` | a contactor is in, or the clamp sees more than about 1 A although the contacts say off. **Missing while `mains_on` is 0**, or while the 24 V wire to the contacts is loose, because the unit can't see the contactors without its 24 V |
| `direction` | 1 forward, -1 backward, 0 standing still. From the contactors' contacts, not from the motor. Missing when `running` can't be known |
| `at_end` | 1 the forward end is reached, -1 the backward end, 0 neither. Missing while both say so |
| `remote_allowed` | the selector is on Remote |
| `tripped` | the overload relay has tripped |
| `supply_fault` | the phase relay finds a phase missing or in the wrong order, or there is no control voltage (look at its fuse) |
| `jammed` | stopped because the current was more than twice `motor_ma` |
| `not_obeyed` | the motor did not start or stop as told, or went the wrong way, or did not leave its end, or a contactor came in without being told. **Send an electrician** |
| `sensor_fault` | the unit can't read its inputs or the direction board, or both ends seem reached at once, or the clamp is broken while `motor_ma` is set |
| `mains_on` | the unit's 24 V supply is there |
| `current_ma` | milliamperes in the clamp's wire |
| `refused` | why the last start was refused, as a [number](https://github.com/boodskap/lora-receiver/blob/main/protocol/PROTOCOL.md#orders-to-motor-units): 10 the selector has to be turned first, 11 wait before it turns round, 12 already at that end, 13 no direction was given |

**`running` = 0 does not mean that the motor is safe to touch.**

With a LoRaWAN gateway the unit can report, but it takes no orders there and stops a running motor at `link_loss_min`. Use the home receiver. [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) is for the reports.

## Its battery

It is there to report a power cut. With the supply connected, the XIAO keeps a full pack full, but charges with only about 50 mA. **To charge it the first time,** press the button at the pack's end, lift that end out, and plug a USB-C charger into the pack. It takes two to three hours. The unit listens all the time, so without its supply a full pack lasts a week or so by our estimate, not months.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell. A cell that is kept full for years in a warm room can swell, so look at it once a year.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **The unit protects nothing by itself.** Interlock, end switches, overload relay, breaker, earth connection and phase relay do their work without it. The pause, the jam check and the time limits are extras.
- **On Local, none of the unit's limits work:** no pause, no longest run, no jam check, no check of the way.
- **It knows only the two ends.** It can't open a gate halfway and does not measure where it is.
- **It does not feel an obstacle softly.** A jam check on the motor's current is far too rough to protect a person.
- **The stop order needs radio.** The receiver repeats it for a minute. If there is no answer, go there.
- **The pause, the rest time, the count of starts and the memory of the red button** begin again after the unit itself restarts, for example without its battery.
- `RESET_AT_MOTOR` in [`config.h`](firmware/reversing_starter/config.h) keeps the page from starting after the red button, a trip or a fault. Leave it on. `LEAVE_END_S` there is the 8 seconds in which it has to leave its end. A slow gate may need more.
- **Privacy.** Orders and reports are signed, so they can't be forged without the key, but they are not encrypted.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the motor control unit and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 220 x 195 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This is a proof of concept. A company that takes it further should at least do this:

**Test what is only calculated**
- Hold and release times of the permit circuit at 0 to 60 °C, with every single part opened and shorted, one at a time.
- Thousands of starts and turns with real contactors, relays and motors from 1 to 7.5 HP, and radio range beside running motors and drives.
- Both contactors ordered at once, in every way that wires can touch, and orders in the middle of a turn.
- How far real gates run on after an end switch, and when a jam shows in the current.
- Surges, bursts and induced voltage on 10 m of panel cable, and swapped or shorted wires at every terminal.
- Heat in the closed case, and pull on the cables with a scale after weeks at 40 °C.

**Improve**
- Two permit relays with forced-guided contacts that are checked against each other before each start, and a line contactor in front of the pair.
- A position sensor, so that a gate can open halfway and the wrong way is noticed at once.
- One main board that has both start relays, without a second board on pins.
- A tested time relay for turning round on Local.
- Terminals that unplug, with the plus named "+24V", because 24 is also the number of a relay contact.
- One certified radio module on the board, signed updates by radio, and keys in a secure element.
- A DIN rail housing with an outside antenna, plug-in terminals, and a supply on board from a certified module.
- A record of who started what, and a second confirmation for starts from far away.

**Ask a test lab about**
- A risk assessment for the machine (ISO 12100) and its control circuit (IEC 60204-1). Whether a remote start is allowed at all depends on the machine.
- The panel as a whole: IEC 61439, and motor starters: IEC 60947-4-1.
- Control gear and electronic equipment: IEC 60947-5-1, IEC 62368-1 or IEC 61010-1, and electromagnetic compatibility for industry (IEC 61000-6-2 and -6-4).
- The rules for powered gates, vents and water structures where you sell it.
- India's quality control orders for switchgear and machinery, which have changed several times. Ask BIS for today's state.
- The lithium cell: IEC 62133-2, with BIS registration in India, and UN 38.3 for transport.
- Equipment type approval of the radio by India's WPC, and the rules of every other country of sale.

This list comes from general knowledge of such products. It is a start for that talk, and not a statement of which rules apply.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/reversing_starter`](firmware/reversing_starter) | The program. `motor_logic.h` decides when a motor may run, `reversing.h` adds the two directions, the pause and the ends, `panel.h` and `direction_board.h` read the boards. `sensor_node.h`, `sensor_link.h`, `order_node.h`, `order_link.h` and `own_key.h` are shared and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, the main circuit board in `pcb` and the direction board in `direction-board` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
