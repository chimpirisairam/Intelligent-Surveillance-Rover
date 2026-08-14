import requests
import csv
import os
import time
from datetime import datetime

ESP32_URL = "http://10.102.7.41/all"

CSV_FILE = "thermal_data.csv"

if not os.path.exists(CSV_FILE):

    with open(CSV_FILE, "w", newline="") as f:

        writer = csv.writer(f)

        writer.writerow([
            "Timestamp",
            "Temperature",
            "Humidity",
            "Pressure",
            "Gas",
            "Blob",
            "MaxTemp",
            "Human",
            "Air"
        ])

print("CSV Logger Started...")

while True:

    try:

        response = requests.get(ESP32_URL, timeout=5)

        data = response.json()

        timestamp = datetime.now().strftime(
            "%Y-%m-%d %H:%M:%S"
        )

        row = [

            timestamp,

            data["temperature"],

            data["humidity"],

            data["pressure"],

            data["gas"],

            data["blob"],

            data["maxTemp"],

            data["human"],

            data["air"]
        ]

        with open(
            CSV_FILE,
            "a",
            newline=""
        ) as f:

            writer = csv.writer(f)

            writer.writerow(row)

        print(row)

    except Exception as e:

        print("Error:", e)

    time.sleep(1)
