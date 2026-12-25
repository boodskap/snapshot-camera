"""Snapshot camera board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
from boardkit import Board, run
b = Board("snapshot_camera", "Snapshot camera board",
          outline=[(-17.9, -20), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20)],
          notes=["Pins as in snapshot_camera.ino: D0 answer from the camera, D6 camera power (HIGH = on), D7 motion.",
                 "The camera board, the motion module and the red light stay in the camera housing, on the 6-wire cable at J4.",
                 "The red light is wired to the camera board's own 3V3 pin, not to this board."])
b.core(xiao=(21.6, 9.6), wio=(21.6, -9.0), rot=-90, d0="ANSWER", d6="CAM_ON", d7="MOTION")
b.battery(plug=(-15.3, 14.0), fet=(15.2, 10.4), res=(15.4, 6.8))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(17.6, -6.4), schottky=(21.2, -6.4), zener_rot=90, schottky_rot=90)
b.radio_caps(c10u=(29.4, -5.0), c100n=(25.5, -9.2), rot10=90)

B = "Camera power switch, off by default"
# The gate network turns the camera on over about a millisecond, so that its capacitors do not pull the battery down
b.add("Q2", "Transistor_FET:AO3401A", "Package_TO_SOT_SMD:SOT-23", "AO3401A", {1: "CAM_GATE", 2: "BAT+", 3: "CAM_PWR"}, (-1.0, 5.6), 0, "AO3401A", "P-channel MOSFET, SOT-23", B)
b.res("R2", "100k", {1: "BAT+", 2: "CAM_GATE"}, (4.4, 7.0), 0, block=B)
b.cap("C3", "100nF", {1: "BAT+", 2: "CAM_GATE"}, (4.4, 4.2), 0, block=B)
b.res("R3", "10k", {1: "CAM_GATE", 2: "CAM_PULL"}, (4.4, 1.4), 0, block=B)
b.add("Q3", "Transistor_BJT:MMBT3904", "Package_TO_SOT_SMD:SOT-23", "MMBT3904", {1: "CAM_BASE", 2: "GND", 3: "CAM_PULL"}, (4.4, -2.4), 0, "MMBT3904", "NPN transistor, SOT-23, pins 1 B, 2 E, 3 C", B)
b.res("R4", "10k", {1: "CAM_ON", 2: "CAM_BASE"}, (4.4, -6.2), 180, block=B)
b.res("R5", "100k", {1: "CAM_BASE", 2: "GND"}, (4.4, -9.0), 0, block=B)
b.cap("C4", "47uF", {1: "CAM_PWR", 2: "GND"}, (-3.2, 1.0), 0, "1206", "X5R 10 V", B)
b.cap("C5", "47uF", {1: "CAM_PWR", 2: "GND"}, (-3.2, -2.0), 0, "1206", "X5R 10 V", B)
B = "The camera's answer"
b.res("R6", "1k", {1: "CAM_D1", 2: "ANSWER"}, (-3.2, -5.4), 0, block=B)
b.res("R7", "100k", {1: "ANSWER", 2: "GND"}, (-3.2, -8.2), 0, block=B)
B = "Motion module, on a quiet supply"
b.res("R8", "1k", {1: "+3V3", 2: "PIR_V"}, (4.4, -12.0), 180, block=B)
b.cap("C6", "47uF", {1: "PIR_V", 2: "GND"}, (-3.2, -11.2), 0, "1206", "X5R 10 V", B)
b.cap("C7", "47uF", {1: "PIR_V", 2: "GND"}, (-3.2, -14.2), 0, "1206", "X5R 10 V", B)
b.res("R9", "100k", {1: "MOTION", 2: "GND"}, (4.4, -15.4), 0, block=B)
b.jst("J4", "XH", 6, "CAMERA", {1: "PIR_V", 2: "GND", 3: "MOTION", 4: "CAM_D1", 5: "GND", 6: "CAM_PWR"}, (-13.6, -15.6), 90, {1: "3V", 2: "-", 3: "MO", 4: "D1", 5: "-", 6: "C+"}, "Cable to the camera housing")
run(b)
