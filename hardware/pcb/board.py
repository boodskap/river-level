"""River level sensor board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
from boardkit import Board, run
# The whole tray, but for the corner where the sensor's cable comes up
b = Board("river_level", "River level sensor board", version="0.1", date="2026-12-26",
          outline=[(-33, -20, 4.5), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20), (-17.9, 9.8, 0), (-33, 9.8)],
          notes=["Pins as in river_level.ino: D6 HIGH = sensor on, D7 the sensor's TX.",
                 "The sensor gets the battery's voltage, 3.4 to 4.2 V. R7 and R8 bring its signal down for the XIAO."])
# The radio boards' pins keep clear of the tray's steel screw heads at (31, 15.5) and (31, -15.5): don't move them outward
b.core(xiao=(19.4, 9.6), wio=(19.4, -9.0), rot=-90, d0=None, d6="SENSOR_ON", d7="DATA")
b.battery(plug=(-15.3, 14.0), fet=(13.0, 10.4), res=(13.2, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(15.8, -6.4), schottky=(19.4, -6.4), zener_rot=90, schottky_rot=90)
b.radio_caps(c10u=(27.6, -5.0), c100n=(23.7, -9.2), rot10=90)

S = "Switches the sensor on"
b.add("Q2", "Transistor_BJT:SS8550", "Package_TO_SOT_SMD:SOT-23", "SS8550", {1: "Q2_B", 2: "BAT+", 3: "SENSOR_PWR"}, (-2.0, 4.6), 180, "SS8550", "PNP transistor, SOT-23, pins 1 B, 2 E, 3 C", S)
b.res("R2", "10k", {1: "BAT+", 2: "Q2_B"}, (4.0, 6.6), 90, block=S)
# 4.7 k: the transistor lets only about 0.1 to 0.2 A through while the two capacitors fill up
b.res("R3", "4.7k", {1: "Q2_B", 2: "Q3_C"}, (4.0, 1.6), 90, block=S)
b.add("Q3", "Transistor_BJT:BC847", "Package_TO_SOT_SMD:SOT-23", "BC847", {1: "Q3_B", 2: "GND", 3: "Q3_C"}, (-2.0, -1.6), 180, "BC847B", "NPN transistor, SOT-23, pins 1 B, 2 E, 3 C", S)
b.res("R4", "10k", {1: "SENSOR_ON", 2: "Q3_B"}, (4.0, -4.0), 90, block=S)
b.res("R5", "100k", {1: "Q3_B", 2: "GND"}, (-2.0, -6.2), 0, block=S)

U = "Ultrasonic sensor"
b.cap("C3", "47uF", {1: "SENSOR_PWR", 2: "GND"}, (-10.0, 6.2), 0, "1206", "X5R 10 V", U)
b.cap("C4", "47uF", {1: "SENSOR_PWR", 2: "GND"}, (-10.0, 2.6), 0, "1206", "X5R 10 V", U)
b.res("R6", "10k", {1: "SENSOR_PWR", 2: "SENSOR_RX"}, (-18.0, -1.0), 0, block=U)
b.res("R7", "10k", {1: "SENSOR_TX", 2: "DATA"}, (-18.0, -4.6), 0, block=U)
b.res("R8", "47k", {1: "DATA", 2: "GND"}, (-10.0, -4.6), 0, block=U)
b.jst("J4", "XH", 4, "SENSOR", {1: "SENSOR_PWR", 2: "GND", 3: "SENSOR_RX", 4: "SENSOR_TX"}, (-25.0, 5.6), 0, {1: "V+", 2: "G", 3: "RX", 4: "TX"}, "Ultrasonic sensor: red, black, yellow, white")
run(b)
