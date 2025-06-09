import paho.mqtt.client as mqtt
import json
import time
from datetime import datetime

# Cloud defination
broker_address = "scity.innovation.com.vn"
port = 1883

# Client defination
client_id = "ForTest"   # client_id 
username  = "ForTest"   # username for authentication
password  = "ForTest"   # password for authentication
device_id = "31bdb5d0-fe7f-44a5-b985-e97341de02d8"

#Topic defination
telemetry_topic = "v1/devices/%s/telemetry"%device_id

def on_connect(client, userdata, flags, rc):
    print("Connected with result code " + str(rc))

def on_publish(client, userdata, mid):
    print("Message Published")

client = mqtt.Client(client_id=client_id)
client.username_pw_set(username,password)  # Thay đổi nếu cần thiết
client.on_connect = on_connect
client.on_publish = on_publish
client.connect(broker_address, port, 0)

lat = "10.8531561"
log = "106.6267258"
payload = {"latitude": lat, "longitude": log, "battery": 4.123}

while True:
    message = json.dumps(payload)
    result = client.publish(telemetry_topic, payload=message)
    time.sleep(1)
    if result.rc == mqtt.MQTT_ERR_SUCCESS:
        print("Message published successfully")
        break
    else:
        print(f"Failed to publish message: {result.rc}")

client.disconnect()
client.loop_stop()