# 🌲 Smart Forest Monitoring and Anti-Poaching System

An AI and IoT-based smart surveillance system developed to detect unauthorized human and vehicle movement while monitoring environmental conditions such as temperature and gas levels in forest areas. The system uses Raspberry Pi, ESP8266, LoRa communication, and deep learning for real-time monitoring and alert generation.

---

## 📌 Features

- Real-time human and vehicle detection using AI
- Environmental monitoring using DHT11 and MQ135 sensors
- Long-range LoRa communication
- OLED display for alert visualization
- Wi-Fi-based WebSocket monitoring
- Real-time alert generation for suspicious activities and fire conditions
- Low-cost and scalable forest monitoring solution

---

## 🛠 Hardware Components

- Raspberry Pi 3B+
- ESP8266 NodeMCU (Transmitter)
- ESP8266 NodeMCU (Receiver)
- Camera Module
- LoRa SX1276 Module (2)
- DHT11 Temperature and Humidity Sensor
- MQ135 Gas Sensor
- SSD1306 OLED Display
- Breadboard / PCB
- Jumper Wires
- 5V Power Supply

---

## 💻 Software Requirements

- Python 3.x
- Arduino IDE
- OpenCV
- TensorFlow
- NumPy
- PySerial
- Imutils
- ArduinoJson Library
- LoRa Library
- DHT Library
- Adafruit SSD1306 Library
- ESP8266WiFi Library

---

## 🧠 AI Model

- SSD MobileNet V2
- TensorFlow Object Detection API
- COCO Pre-trained Dataset

---

## 📂 Project Structure

```text
Smart-Forest-Monitoring-and-Anti-Poaching-System
│
├── AI_Detection
├── Transmitter
├── Receiver
├── Model
├── Images
├── Documents
├── Demo
├── Hardware
├── Software
├── Dataset_Info
├── README.md
├── requirements.txt
├── LICENSE
└── .gitignore
```

---

## ⚙️ Working Principle

1. The camera continuously captures live video.
2. Raspberry Pi processes the video using the SSD MobileNet V2 model.
3. Humans and vehicles are detected in real time.
4. Detection alerts are sent to the ESP8266 transmitter through serial communication.
5. DHT11 and MQ135 sensors monitor temperature, humidity, and gas levels.
6. The ESP8266 transmits alerts using LoRa.
7. The receiver displays alerts on the OLED display and shares data through WebSocket over Wi-Fi.

---

## 📊 Experimental Results

- Successful real-time human detection
- Successful vehicle detection
- Temperature and gas monitoring
- Fire alert generation
- Reliable long-range LoRa communication
- Real-time OLED alert display

---

## 📸 Project Images

Add the following images in the `Images` folder:

- System Architecture
- Flowchart
- Experimental Setup
- Person Detection
- Receiver OLED Display
- Web Dashboard (Optional)

---

## 🚀 Future Scope

- Deploy lightweight AI models such as Tiny YOLO
- Integrate GPS for location tracking
- Add thermal and flame sensors
- Develop a mobile application for remote monitoring
- Deploy in wildlife sanctuaries and national parks

---

## 👨‍💻 Authors

- Yashwantha H G
- Uday H S
- Nagendra Prasad C
- Rahul T S

Department of Electronics and Communication Engineering

P.E.S. College of Engineering, Mandya

---

## 📄 License

This project is released under the MIT License.

---

## ⭐ Support

If you found this project useful, please consider giving it a ⭐ on GitHub.