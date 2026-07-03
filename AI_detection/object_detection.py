import cv2
import os
import serial
import serial.tools.list_ports
import time

# --- SERIAL SETUP ---
SERIAL_PORT = '/dev/ttyUSB0'
BAUD_RATE = 115200

def connect_serial(port, baud):
    try:
        s = serial.Serial(port, baud, timeout=1)
        time.sleep(2)  # Wait for ESP32 to boot after reset
        print("[✓] Connected to ESP32 via USB")
        return s
    except Exception as e:
        print(f"[!] Could not connect to ESP32: {e}")
        return None

def safe_write(ser, data, port, baud):
    """Try to write; reconnect once if it fails."""
    try:
        ser.write(data)
        return ser
    except (serial.SerialException, OSError) as e:
        print(f"[!] Serial write failed: {e}. Attempting reconnect...")
        try:
            ser.close()
        except:
            pass
        time.sleep(1)
        new_ser = connect_serial(port, baud)
        if new_ser:
            try:
                new_ser.write(data)
                print("[✓] Reconnected and sent alert.")
            except Exception as e2:
                print(f"[!] Reconnect write also failed: {e2}")
        return new_ser

ser = connect_serial(SERIAL_PORT, BAUD_RATE)

# --- MODEL SETUP ---
MODEL_DIR = os.path.expanduser("~/Desktop/my_python_project/ssdlite_mobilenet_v2_coco_2018_05_09")
WEIGHTS = os.path.join(MODEL_DIR, "frozen_inference_graph.pb")
PROTO = os.path.join(MODEL_DIR, "ssdlite_mobilenet_v2_coco_2018_05_09.pbtxt")
net = cv2.dnn.readNetFromTensorflow(WEIGHTS, PROTO)

cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

last_alert_time = 0
frame_count = 0

TARGET_CLASSES = {1: "Person", 2: "Bicycle", 3: "Car", 4: "Motorcycle", 6: "Bus", 8: "Truck"}

while True:
    ret, frame = cap.read()
    if not ret:
        break

    frame_count += 1
    if frame_count % 3 != 0:
        continue

    blob = cv2.dnn.blobFromImage(cv2.resize(frame, (300, 300)), size=(300, 300), swapRB=True, crop=False)
    net.setInput(blob)
    detections = net.forward()

    alert_triggered = False

    for i in range(detections.shape[2]):
        confidence = detections[0, 0, i, 2]
        if confidence > 0.3:
            idx = int(detections[0, 0, i, 1])
            if idx in TARGET_CLASSES:
                alert_triggered = True
                label = TARGET_CLASSES[idx]
                box = detections[0, 0, i, 3:7] * \
                      [frame.shape[1], frame.shape[0], frame.shape[1], frame.shape[0]]
                (x1, y1, x2, y2) = box.astype("int")
                cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 255, 0), 2)
                cv2.putText(frame, f"{label} {confidence:.2f}", (x1, y1-10),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 2)

    if alert_triggered and time.time() - last_alert_time > 10:
        print("!! ALERT: Person/Vehicle Detected - Sending Serial to ESP32 !!")
        if ser:
            ser = safe_write(ser, b"AAA\n", SERIAL_PORT, BAUD_RATE)
        last_alert_time = time.time()

    cv2.imshow("Forest Guard Serial", frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
if ser:
    ser.close()
cv2.destroyAllWindows()