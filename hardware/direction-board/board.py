"""Direction board: adds the second start relay and three contacts to the motor control unit, for a motor that
runs both ways. It is soldered onto the EXTENSION pins of the unit's board. x and y are the case's own, as on that board."""
from boardkit import Board, run
b = Board("direction_board", "Direction board, 24 V only",
          outline=[(-22.0, 47.2), (-13.4, 47.2), (-13.4, 51.0), (-7.9, 51.0), (-7.9, 85.4), (-29.2, 85.4), (-29.2, 56.7), (-22.0, 56.7)],
          radius=0.6, date="2026-12-26",
          texts=[(t, -11.0 - 3.5 * i, 75.6, {"size": 0.9}) for i, t in enumerate(("S2", "M2", "E1", "E2"))],
          fed=("+3V3",),
          notes=["Sits on the EXTENSION pins of the motor control unit's board. Its 24 V come back through the contacts and the coil.",
                 "S2 switches the 24 V coil of the bought start relay for BACKWARD to minus. No mains voltage comes to this board.",
                 "M2 is the backward contactor's contact, E1 and E2 the relays of the end switches: 24 V while the way is free.",
                 "The port expander on the unit's board selects U1 through pin 6 (LOW) and switches Q1 through pin 7 (HIGH).",
                 "The program reads the half supply at CH3 to know that this board is there."])
b.add("J1", "Connector_Generic:Conn_02x04_Odd_Even", "boodskap:Holes_for_pins_from_below_2x04", "TO THE UNIT",
      {1: "+3V3", 2: "GND", 3: "SCK", 4: "MISO", 5: "MOSI", 6: "ADC_CS", 7: "START2_ON", 8: None}, (-17.6, 56.6), 0,
      "no part: holes for the unit's pins", "Eight holes. The EXTENSION pins of the unit's board are soldered in here", "Unit", bom=False)
B = "Plug for four more wires of the panel cable"
b.add("J2", "Connector_Generic:Conn_01x04", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-4-3.5-H_1x04_P3.50mm_Horizontal", "PANEL 2",
      {1: "START2-", 2: "IN_RUN2", 3: "IN_END1", 4: "IN_END2"}, (-11.0, 79.8), 180, "PT 1,5/ 4-3,5-H", "Screw terminal, 4 poles, 3.5 mm, at most 9 mm high", B)
B = "Start pulse, backward"
b.add("Q1", "Transistor_FET:AO3400A", "Package_TO_SOT_SMD:SOT-23", "AO3422", {1: "Q1_GATE", 2: "GND", 3: "START2-"}, (-17.75, 73.0), 0, "AO3422", "N-channel MOSFET 55 V, on at 2.5 V, SOT-23, pins 1 G, 2 S, 3 D", B)
b.res("R1", "1k", {1: "START2_ON", 2: "Q1_GATE"}, (-10.65, 53.1), 0, block=B)
b.res("R2", "100k", {1: "Q1_GATE", 2: "GND"}, (-23.4, 73.0), 0, block=B)
b.add("D1", "Device:D_Zener", "Diode_SMD:D_SMA", "SMAJ28A", {1: "START2-", 2: "GND"}, (-12.1, 72.3), 0, "SMAJ28A", "Surge diode 28 V, one direction, SMA, takes the relay coil's kick", B)
B = "Three contacts in the panel, 24 V through a closed contact"
for i, n in enumerate(("RUN2", "END1", "END2")):
    y = 69.4 - 3.4 * i
    b.res(f"R{3 + i}", "3.3k", {1: f"IN_{n}", 2: f"{n}_LED"}, (-26.75, y), 0, "1206", block=B)
    b.add(f"U{2 + i}", "Isolator:TLP291", "Package_SO:SOIC-4_4.55x2.6mm_P1.27mm", "TLP291", {1: f"{n}_LED", 2: "GND", 3: "GND", 4: f"{n}_N"}, (-20.0, y), 0, "TLP291", "Optocoupler, SO-4", B)
    b.res(f"R{6 + i}", "10k", {1: f"{n}_N", 2: "+3V3"}, (-26.8 + 3.8 * i, 60.0), 0, block=B)
B = "Converter"
b.add("U1", "Analog_ADC:MCP3204", "Package_SO:SOIC-14_3.9x8.7mm_P1.27mm", "MCP3204", {1: "RUN2_N", 2: "END1_N", 3: "END2_N", 4: "HALF", 5: None, 6: None, 7: "GND", 8: "ADC_CS", 9: "MOSI", 10: "MISO", 11: "SCK", 12: "GND", 13: "+3V3", 14: "+3V3"},
      (-11.75, 63.6), 0, "MCP3204-CI/SL", "12-bit converter with four inputs, SPI, SOIC-14", B)
b.cap("C1", "100nF", {1: "+3V3", 2: "GND"}, (-10.0, 69.4), 0, block=B)
b.res("R9", "100k", {1: "+3V3", 2: "ADC_CS"}, (-10.65, 55.7), 0, block=B)
b.res("R10", "10k", {1: "+3V3", 2: "HALF"}, (-26.8, 58.0), 0, block=B)
b.res("R11", "10k", {1: "HALF", 2: "GND"}, (-23.0, 58.0), 0, block=B)
run(b)
