# test.py

import sys
import json
import threading
import time

from PrintLog import *
from Serial import *

LOG_NAME = "Local_config"

pause_monitor = False
monitor_lock = threading.Lock()

def timeout_monitor():
    global pause_monitor
    while True:
        with monitor_lock:
            paused = pause_monitor

        if paused:
            time.sleep(0.1)
            continue
        found, _ = waitMsg("DONE", timeout=0.5, print_result=False)
        if found:
            print("\n")
            PrintLog(PaintStr("Configuration timeout on ESP32, exiting...", "yellow"))
            CloseSerial()
            CloseLog()
            time.sleep(1)
            os._exit(0)

def interactive_send():
    global pause_monitor

    print("\n======== CMD ========")
    print("- 'Readall' to read all system configuration")
    print("- 'AT' for AT commands on RAK module")
    print("- 'Exit' to go back")

    while True:
        try:
            cmd = input(">> Enter command: ").strip()
            with monitor_lock:
                pause_monitor = True
        except EOFError:
            break  # Safe exit if interrupted

        if cmd.lower() == "exit":
            break

        send(f"{cmd.upper()}\n")
        found, msg = waitMsg("---EOF---", timeout=2)
        if found:
            PrintLog(PaintStr(f"Response:\n{msg}", "green"))
        else:
            PrintLog(PaintStr("No EOF received", "red"))

        with monitor_lock:
            pause_monitor = False

def load_config_and_send(config_file):
    try:
        with open(config_file, "r", encoding="utf-8") as f:
            config = json.load(f)
    except Exception as e:
        PrintLog(PaintStr(f"Failed to read config file: {e}", "red"))
        return

    if not config:
        PrintLog(PaintStr("Empty or invalid CONFIG", "red"))
        return

    def send_config_command(cmd):
        send(f"{cmd}\n")
        waitMsg("---EOF---")

    for key, value in config.items():
        if key == "Network Join Mode" and value:
            send_config_command(f"NWJOINMODE:{value}")
            subconfig = config.get(value, {})
            for cmd, data in subconfig.items():
                send_config_command(f"{cmd}:{data}")
        elif key == "Class":
            send_config_command(f"CLASS:{value}")
        elif key == "Interval":
            send_config_command(f"INTERVAL:{value}")
        elif key == "Band":
            send_config_command(f"BAND:{value}")
        elif key == "Data Rate":
            send_config_command(f"DR:{value}")
        elif key == "Adaptive Rate":
            send_config_command(f"ADR:{value}")

    return

def exit():
    send("---EOF---\n")
    found, _ = waitMsg("OK")
    if found:
        print("\n")
        PrintLog(PaintStr("Exiting...", "yellow"))
        CloseSerial()
        CloseLog()
        time.sleep(1)
        os._exit(0)
    else:
        PrintLog(PaintStr("No OK received after configuration", "red"))

def main():
    global pause_monitor
    if len(sys.argv) >= 2:
        serial_port = sys.argv[1]
    else:
        serial_port = input("Enter Serial Port (e.g., COM3): ").strip()

    OpenLog(LOG_NAME)
    OpenSerial(serial_port, HWFlowControl=False, monitorSignals=False)

    monitor_thread = threading.Thread(target=timeout_monitor, daemon=True)
    monitor_thread.start()

    while True:
        print("\n================= Menu =================")
        print("1. Read all configuration or send manual command")
        print("2. Load config JSON and configure ESP32")
        print("3. Exit")
        with monitor_lock:
            pause_monitor = False

        choice = input("Select option (1/2/3): ").strip()
        if choice == "1":
            interactive_send()
        elif choice == "2":
            path = input("Enter path to JSON config file: ").strip()
            with monitor_lock:
                pause_monitor = True
            load_config_and_send(path)
            with monitor_lock:
                pause_monitor = False
        elif choice == "3":
            with monitor_lock:
                pause_monitor = True
            exit()
            with monitor_lock:
                pause_monitor = False
        else:
            print("Invalid option.")

if __name__ == "__main__":
    main()
