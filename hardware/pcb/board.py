"""Motor control unit, 24 V side only. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("motor_control_unit", "Motor control unit, 24 V only",
          # The corner is left out for the battery pack's wires. The wall screws lie beyond x = -30 and 30
          outline=[(-29.6, 44.4), (-25.2, 44.4), (-25.2, 41.7, .5), (29.6, 41.7), (29.6, 101.0), (-29.6, 101.0)],
          radius=0.6, layers=4, date="2026-12-26",
          holes=[(26.5, 43.9, 2.2), (-21.0, 43.9, 2.2), (16.1, 98.0, 2.2), (-26.8, 98.0, 2.2)],
          texts=[("24 V ONLY", 23.0, 86.6, {"size": 1.2}), ("NO MAINS", 23.0, 84.2, {"size": 1.2}), ("+", 26.7, 88.9), ("-", 21.6, 88.9)]
                + [(t, 11.0 - 3.5 * i, 91.2) for i, t in enumerate(("24", "P", "S", "24", "R", "M", "T", "V", "A", "B"))],
          fed=("DCP_PWR", "OUT24"),
          notes=["Pins as in the program: D0 current clamp, D6 selects the port expander U5 (LOW), D7 drives the run permit.",
                 "The run permit is on only while D7 keeps changing: C6 and C8 block a steady level.",
                 "Q3 and Q4 are in series, each with its own drive, so that one failed transistor can't keep the motor running.",
                 "PERMIT and START each switch the 24 V coil of a bought relay. No mains voltage comes to this board.",
                 "SUPPLY takes 24 V DC, 10 % more or less, from a certified isolated power supply. Its minus is this board's GND."])
b.core(xiao=(1.4, 57.0), wio=(20.0, 57.0), rot=0, d0="CLAMP_ADC", d6="EXP_CS", d7="PERMIT_DRIVE")
b.battery(plug=(-26.4, 50.4), fet=(8.6, 44.0), res=(12.7, 44.0))
b.radio_caps(c10u=(20.7, 44.0), c100n=(16.7, 44.0))
SMA, SMB, SOT = "Diode_SMD:D_SMA", "Diode_SMD:D_SMB", "Package_TO_SOT_SMD:SOT-23"
T = "TerminalBlock_Phoenix:TerminalBlock_Phoenix_"
B = "Supply, 24 V DC"
b.add("J2", "Connector_Generic:Conn_01x02", T + "MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal", "SUPPLY 24V", {1: "DCIN_PWR", 2: "GND"}, (26.7, 95.6), 180, "MKDS 1,5/ 2-5,08", "Screw terminal, 2 poles, 5.08 mm", B)
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_1812_4532Metric", "0.3A 60V", {1: "DCIN_PWR", 2: "DCF_PWR"}, (1.6, 83.6), 0, "PTC 0.3 A hold, 60 V, 1812", "Resettable fuse 0.3 A hold, 60 V, 1812", B)
b.add("D2", "Device:D_Schottky", SMA, "SS110", {1: "DCP_PWR", 2: "DCF_PWR"}, (-4.4, 83.2), 90, "SS110", "Schottky diode 100 V 1 A, SMA, against swapped wires", B)
b.add("D3", "Device:D_Zener", SMB, "SMBJ28A", {1: "DCP_PWR", 2: "GND"}, (1.9, 79.0), 0, "SMBJ28A", "Surge diode 28 V, one direction, SMB", B)
b.add("C3", "Device:C_Polarized", "Capacitor_THT:CP_Radial_D8.0mm_P3.50mm", "22uF 100V", {1: "DCP_PWR", 2: "GND"}, (12.2, 85.2), 0, "22 uF 100 V, 8 mm, at most 12 mm high", "Electrolytic capacitor 22 uF 100 V", B)
b.cap("C4", "100nF", {1: "DCP_PWR", 2: "GND"}, (7.6, 82.4), 90, "0805", "X7R 100 V", B)
b.add("U4", "Converter_DCDC:R-78HB5.0-0.5", "Converter_DCDC:Converter_DCDC_RECOM_R-78HB-0.5L_THT", "R-78HB5.0-0.5L", {1: "DCP_PWR", 2: "GND", 3: "V5_PWR"}, (10.2, 77.1), 270, "R-78HB5.0-0.5L", "Converter to 5 V, 9 to 72 V in, bent pins", B)
b.cap("C5", "10uF", {1: "V5_PWR", 2: "GND"}, (6.0, 74.6), 90, "0805", "X5R 16 V", B)
b.add("D4", "Device:D_Schottky", SMA, "SS14", {1: "+5V", 2: "V5_PWR"}, (0.6, 74.4), 0, "SS14", "Schottky diode 40 V 1 A, SMA, so that USB can't feed the converter", B)
b.res("R4", "2.2k", {1: "+5V", 2: "GND"}, (-5.6, 74.6), 90, "1206", block=B)
B = "Plug for the panel cable"
b.add("J3", "Connector_Generic:Conn_01x10", T + "PT-1,5-10-3.5-H_1x10_P3.50mm_Horizontal", "PANEL",
      {1: "OUT24", 2: "PERMIT-", 3: "START-", 4: "OUT24", 5: "IN_REMOTE", 6: "IN_RUN", 7: "IN_TRIP", 8: "IN_SUPPLY", 9: "CLAMP_SIG", 10: "CLAMP_MID"},
      (11.0, 95.6), 180, "PT 1,5/10-3,5-H", "Screw terminal, 10 poles, 3.5 mm", B)
b.add("F2", "Device:Polyfuse", "Fuse:Fuse_1812_4532Metric", "0.2A 60V", {1: "DCP_PWR", 2: "OUT24"}, (-9.2, 79.6), 90, "PTC 0.2 A hold, 60 V, 1812", "Resettable fuse 0.2 A hold, 60 V, 1812", B)
B = "Port expander"
b.add("U5", "boodskap:MCP23S17_SO", "Package_SO:SOIC-28W_7.5x17.9mm_P1.27mm", "MCP23S17",
      {11: "EXP_CS", 12: "LORA_SCK", 13: "LORA_MOSI", 14: "LORA_MISO", 15: "GND", 16: "GND", 17: "GND", 18: "+3V3", 9: "+3V3", 10: "GND",
       1: "REMOTE_N", 2: "RUN_N", 3: "TRIP_N", 4: "SUPPLY_N", 5: "START_ON", 6: "LIGHT", 21: "EXT_CS", 22: "EXT_IO", **{n: None for n in (7, 8, 19, 20, 23, 24, 25, 26, 27, 28)}}, (20.0, 56.0), 0, "MCP23S17-E/SO", "Port expander on SPI, SOIC-28", B)
b.cap("C10", "100nF", {1: "+3V3", 2: "GND"}, (6.4, 70.4), 0, block=B)
b.res("R5", "100k", {1: "+3V3", 2: "EXP_CS"}, (-11.4, 53.4), 0, block=B)
b.add("D8", "Device:LED", "LED_SMD:LED_0805_2012Metric", "green", {1: "GND", 2: "LED_A"}, (-11.4, 48.8), 0, "LED green 0805", "Light: the run permit is on", B)
b.res("R20", "1k", {1: "LIGHT", 2: "LED_A"}, (-11.4, 51.0), 0, block=B)
b.add("J4", "Connector_Generic:Conn_02x04_Odd_Even", "Connector_PinHeader_2.54mm:PinHeader_2x04_P2.54mm_Vertical", "EXTENSION",
      {1: "+3V3", 2: "GND", 3: "LORA_SCK", 4: "LORA_MISO", 5: "LORA_MOSI", 6: "EXT_CS", 7: "EXT_IO", 8: "+5V"}, (-17.6, 56.6), 0, "Pin header 2x4, 2.54 mm", "For an add-on board: three currents, or RS485", B)
B = "Run permit: two transistors in series, each on only while D7 keeps changing"
for r1, c1, d, c2, r2, q, y in (("R6", "C6", "D5", "C7", "R7", "Q3", 74.0), ("R8", "C8", "D6", "C9", "R9", "Q4", 69.2)):
    b.res(r1, "1k", {1: "PERMIT_DRIVE", 2: f"{q}_AC"}, (-12.7, y), 180, block=B)
    b.cap(c1, "1uF", {1: f"{q}_AC", 2: f"{q}_X"}, (-16.4, y), 180, block=B)
    b.add(d, "Diode:BAT54S", SOT, "BAT54S", {1: "GND", 2: f"{q}_GATE", 3: f"{q}_X"}, (-20.8, y), 0, "BAT54S", "Two Schottky diodes in series, SOT-23", B)
    b.cap(c2, "4.7uF", {1: f"{q}_GATE", 2: "GND"}, (-26.4, y + .3), 180, block=B)
    b.res(r2, "100k", {1: f"{q}_GATE", 2: "GND"}, (-26.4, y - 2.0), 180, block=B)
FET = ("AO3422", "N-channel MOSFET 55 V, on at 2.5 V, SOT-23, pins 1 G, 2 S, 3 D")
b.add("Q3", "Transistor_FET:AO3400A", SOT, "AO3422", {1: "Q3_GATE", 2: "GND", 3: "PERMIT_MID"}, (-26.0, 64.2), 0, *FET, B)
b.add("Q4", "Transistor_FET:AO3400A", SOT, "AO3422", {1: "Q4_GATE", 2: "PERMIT_MID", 3: "PERMIT-"}, (-20.6, 64.2), 0, *FET, B)
b.add("D7", "Diode:1N4007", SMA, "M7", {1: "OUT24", 2: "PERMIT-"}, (-25.4, 60.0), 0, "M7 (1N4007)", "Diode 1 A, SMA, takes the relay coil's kick", B)
B = "Start pulse"
b.add("Q5", "Transistor_FET:AO3400A", SOT, "AO3422", {1: "Q5_GATE", 2: "GND", 3: "START-"}, (-14.0, 64.2), 0, *FET, B)
b.res("R10", "1k", {1: "START_ON", 2: "Q5_GATE"}, (-11.4, 61.0), 0, block=B)
b.res("R11", "100k", {1: "Q5_GATE", 2: "GND"}, (-11.4, 58.2), 0, block=B)
b.add("D9", "Diode:1N4007", SMA, "M7", {1: "OUT24", 2: "START-"}, (-25.4, 56.4), 0, "M7 (1N4007)", "Diode 1 A, SMA, takes the relay coil's kick", B)
B = "Four contacts in the panel, 24 V through a closed contact"
for i, n in enumerate(("REMOTE", "RUN", "TRIP", "SUPPLY")):
    y = 88.0 - 3.4 * i
    b.res(f"R{12 + i}", "3.3k", {1: f"IN_{n}", 2: f"{n}_LED"}, (-26.8, y), 0, "1206", block=B)
    b.add(f"U{6 + i}", "Isolator:TLP291", "Package_SO:SOIC-4_4.55x2.6mm_P1.27mm", "TLP291", {1: f"{n}_LED", 2: "GND", 3: "GND", 4: f"{n}_N"}, (-20.2, y), 0, "TLP291", "Optocoupler, SO-4", B)
    b.res(f"R{16 + i}", "10k", {1: f"{n}_N", 2: "+3V3"}, (-13.7, y + .6), 0, block=B)
B = "Current clamp, held at half of the supply"
b.add("U3", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "CLAMP_SIG", 2: "GND", 3: "CLAMP_MID", 4: "CLAMP_MID", 5: None, 6: "CLAMP_SIG"}, (-8.8, 87.4), 0, "USBLC6-2SC6", "Protection against static and surges for two wires, SOT-23-6", B)
b.res("R2", "470k", {1: "+3V3", 2: "CLAMP_MID"}, (-11.0, 46.2), 0, block=B)
b.res("R3", "470k", {1: "CLAMP_MID", 2: "GND"}, (-11.0, 43.8), 0, block=B)
b.cap("C11", "1uF", {1: "CLAMP_MID", 2: "GND"}, (-15.4, 46.2), 0, block=B)
b.res("R21", "10k", {1: "CLAMP_SIG", 2: "CLAMP_ADC"}, (-9.4, 64.6), 90, block=B)
run(b)
