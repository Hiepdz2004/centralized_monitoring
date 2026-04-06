🚀 Hệ Thống Giám Sát Mạng Kết Hợp IoT
📌 Tổng quan

Đây là dự án xây dựng hệ thống giám sát mạng kết hợp IoT, tích hợp giữa giám sát hạ tầng mạng và theo dõi môi trường theo thời gian thực.

Hệ thống sử dụng:

PRTG để giám sát thiết bị mạng trong EVE-NG
ESP32 + DHT11 để thu thập nhiệt độ, độ ẩm
Node-RED để xử lý và hiển thị dữ liệu
MQTT để giao tiếp giữa các thành phần

👉 Cho phép:

Giám sát hệ thống mạng
Theo dõi môi trường phòng máy
Điều khiển thiết bị từ xa (quạt, LED)
Cảnh báo khi có sự cố


🧠 Kiến trúc hệ thống
[EVE-NG Network Lab] ---> [PRTG Monitoring]
                                 |
                                 | REST API
                                 v
                         [Node-RED Dashboard]
                                 |
                                 | MQTT
                                 v
                              [ESP32]
                                 |
                                 v
                        [Sensor & Thiết bị]


⚙️ Công nghệ sử dụng
🌐 Giám sát mạng
PRTG Network Monitor
EVE-NG (mô phỏng mạng)
🤖 IoT & phần cứng
ESP32
Cảm biến DHT11
Relay (điều khiển quạt)
LED
🔗 Giao tiếp
MQTT Protocol
REST API (PRTG API)
💻 Xử lý & hiển thị
Node-RED
Node-RED Dashboard
☁️ Triển khai
VPS / Cloud (Docker – tùy chọn)


🔥 Tính năng chính
📡 Giám sát thiết bị mạng qua PRTG
🌡️ Đo nhiệt độ, độ ẩm thời gian thực
📊 Dashboard trực quan
🎛️ Điều khiển quạt & LED từ xa
🔁 Chế độ tự động theo ngưỡng
⏱️ Override thủ công (tự reset sau 30s)
🚨 Cảnh báo qua Telegram
🔄 Đồng bộ trạng thái thiết bị (ON/OFF)



📡 MQTT Topics
Dữ liệu cảm biến
    from-esp32/temp
    from-esp32/humi

Trạng thái thiết bị
    from-esp32/fan
    from-esp32/led

Điều khiển
    to-esp32/fan/on
    to-esp32/fan/off
    to-esp32/led/on
    to-esp32/led/off


⚡ Nguyên lý hoạt động
PRTG giám sát các thiết bị mạng trong EVE-NG
Node-RED gọi API từ PRTG để lấy dữ liệu mạng
ESP32 đọc dữ liệu từ cảm biến DHT11
Dữ liệu được gửi qua MQTT Broker
Node-RED Dashboard hiển thị dữ liệu
Người dùng có thể điều khiển thiết bị
Hệ thống tự động:
Bật quạt khi nhiệt độ cao
Gửi cảnh báo Telegram
Cập nhật trạng thái thiết bị


🛠️ Hướng dẫn cài đặt
1. ESP32
Upload code trong thư mục /esp32
Cấu hình WiFi và MQTT
2. MQTT Broker
Cài Mosquitto hoặc dùng cloud MQTT
Cấu hình địa chỉ broker
3. Node-RED
Import file flows.json
Cấu hình:
MQTT
PRTG API
4. PRTG + EVE-NG
Tạo topology mạng trong EVE-NG
Cấu hình sensor trong PRTG
Bật API


