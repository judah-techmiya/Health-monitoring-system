import serial
import pyttsx3
import time
import os

os.system("")  # ✅ Prevent Windows terminal freeze

# ✅ Change COM port to your Arduino port
SERIAL_PORT = "COM6"
BAUD_RATE = 115200

ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)

# ✅ Alert interval (seconds between repeated warnings)
ALERT_INTERVAL = 10

# Track last alert times
last_alert_time = {
    "bpm_high": 0,
    "bpm_low": 0,
    "spo2_low": 0,
    "temp_high": 0,
    "temp_low": 0,
    "no_finger": 0
}


def speak_limited(alert_key, message):
    current_time = time.time()
    if current_time - last_alert_time[alert_key] >= ALERT_INTERVAL:
        print("VOICE ALERT:", message)

        # ✅ Re-initialize voice each time to prevent freezing
        engine = pyttsx3.init()
        engine.setProperty('rate', 160)
        engine.setProperty('volume', 1.0)

        engine.say(message)
        engine.runAndWait()
        engine.stop()

        last_alert_time[alert_key] = current_time


print("🔄 Monitoring Started...")

while True:
    try:
        data = ser.readline().decode(errors='ignore').strip()

        if data and "BPM:" in data:
            print(data)

            parts = data.split("|")
            bpm = int(parts[0].split(":")[1])
            spo2 = int(parts[1].split(":")[1])
            temp = float(parts[2].split(":")[1].replace("°F", ""))

            # ✅ No finger alert
            if bpm == 0 and spo2 == 0:
                speak_limited("no_finger", "Place your finger properly on the sensor")
                continue

            # ✅ Heart Rate Alerts
            if bpm > 120:
                speak_limited("bpm_high", "Warning, heart rate is very high")
            elif bpm < 50:
                speak_limited("bpm_low", "Warning, heart rate is low")

            # ✅ SpO2 alert
            if spo2 < 94:
                speak_limited("spo2_low", "Attention, oxygen level is low")

            # ✅ Temperature Alerts
            if temp > 100:
                speak_limited("temp_high", "High body temperature detected")
            elif temp < 80:
                speak_limited("temp_low", "Low body temperature detected")

        time.sleep(0.2)

    except KeyboardInterrupt:
        print("🛑 Monitoring Stopped")
        break