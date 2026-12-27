# Báo cáo tuần 1 – Nhận diện đèn giao thông trong Autoware
## 1. Mục tiêu

- Tìm hiểu cách Autoware xác định vị trí đèn và nhận diện tín hiệu. 
- Xây dựng một module C++ đơn giản để thực hành luồng nhận ảnh, phân loại và gửi kết quả qua ROS 

## 2. Tìm hiểu Autoware và Perception

### 2.1. Đèn nằm ở đâu và đang báo hiệu gì?

Trong Autoware, Perception xử lý dữ liệu cảm biến để cung cấp thông tin về môi trường cho các khối khác. Với đèn giao thông, cần giải quyết hai bài toán:

- Detection: xác định vùng ảnh chứa đèn (ROI) và liên kết với đèn trên bản đồ.
- Classification: xác định màu và hình dạng tín hiệu trong vùng đã chọn.

### 2.2. Luồng xử lý đã đọc trong mã nguồn autoware_traffic_light_pipeline/traffic_light_recognition.cpp

 Sơ đồ tóm tắt nhánh xử lý trong `TrafficLightRecognition::run()`.

```mermaid
flowchart TD
    A["Bản đồ + tuyến đường + TF + CameraInfo"] --> B["Map-based Detector"]
    B --> C["Expected ROI"]
    B --> D["Rough ROI"]
    E["Image"] --> F["Whole Image Detector · YOLOX"]
    C --> G["Selector"]
    D --> G
    F -->|Detected ROI| G
    G --> H["Selected ROI"]
    H --> I["Car Classifier"]
    H --> J["Pedestrian Classifier"]
    I --> K["Category Merger"]
    J --> K
    K --> L["Kết quả tín hiệu"]
```

| Thuật ngữ | Ý nghĩa |
|---|---|
| Expected ROI | Vị trí đèn dự kiến sau khi chiếu từ bản đồ lên ảnh |
| Rough ROI | Vùng tìm kiếm rộng hơn để tính đến sai lệch khi chiếu |
| Detected ROI | Vùng đèn mà mô hình phát hiện trên ảnh |
| Selected ROI | Vùng được chọn sau khi đối chiếu các kết quả |

Bản đồ cung cấp vị trí dự kiến và thông tin liên kết đèn với tuyến đường. YOLOX cung cấp bằng chứng từ ảnh hiện tại. Hai nguồn này giúp Selector chọn vùng đưa vào bộ phân loại.


### 2.3. Tổ chức mã nguồn

| File | Hàm chính | Vai trò |
|---|---|---|
| `traffic_light_recognition_node.cpp` | `sync_callback()` | Tiếp nhận ảnh và thông tin camera đã đồng bộ, gọi thuật toán và phát kết quả |
| `traffic_light_recognition.cpp` | `run()` | Điều phối phát hiện, chọn ROI, phân loại và tổng hợp kết quả |


## 3. Kiến thức đã học và áp dụng

| Chủ đề | Cách áp dụng |
|---|---|
| C++ | Constructor khởi tạo Node. Smart pointer quản lý Publisher và Subscription. File `.hpp` khai báo class, file `.cpp` triển khai phương thức. |
| ROS 2 | Timer kích hoạt việc phát ảnh. Executor điều phối callback khi ảnh đến. Các Node trao đổi qua Topic với kiểu message và QoS tương thích. |
| OpenCV | Cắt ROI, chuyển BGR sang HSV, dùng `inRange()` tạo mặt nạ và `countNonZero()` đếm pixel từng màu. |
| Dữ liệu ảnh | `cv_bridge` chuyển đổi giữa `sensor_msgs/msg/Image` và `cv::Mat`. H


## 4. Quá trình xây dựng module

Môi trường thực hành gồm Ubuntu 26.04.1 LTS, ROS 2 Lyrical, OpenCV 4.10.0, G++ 15.2.0, CMake 4.2.3 và colcon.

| Phiên bản | Chức năng | Thành phần dùng trong hệ thống V3 |
|---|---|---|
| V1 | Truyền chuỗi trạng thái và mô phỏng hành động | `traffic_light_subscriber` |
| V2 | Phát và hiển thị bốn ảnh PNG 640 × 380 | `image_publisher` |
| V3 | Phân loại màu trong ROI cố định và phát kết quả | `traffic_light_classifier_node` |

```mermaid
flowchart TD
    A["V2 · Image Publisher"] -->|/camera/image_raw| B["V3 · Classifier Node"]
    B --> C["classify(frame)"]
    C --> D["Nhãn màu hoặc unknown"]
    D --> E["Vẽ ROI và hiển thị nhãn"]
    D -->|/traffic_light/status| F["V1 · Traffic Light Subscriber"]
    F --> G["Hành động mô phỏng"]
```


## 5. Kết quả thực nghiệm
### Kết quả kiểm tra ROS 2 Node và Topic
![Kết quả Node và Topic](images/node_topic_result.png)
### Kết quả nhận diện đèn giao thông 
![RED](images/red_result.png)

## 6. Tổng kết
- Xây dựng  module nhận diện đèn giao thông V3 bằng ROS 2, C++ và OpenCV.
- Kiểm tra thành công quá trình giao tiếp giữa các Node thông qua Topic.
- Nhận diện được bốn trạng thái: RED, YELLOW, GREEN và UNKNOWN trên ảnh mô phỏng.
- Module còn sử dụng ROI và ngưỡng HSV cố định, chưa kiểm thử trên ảnh thực tế, chưa tích hợp YOLOX vào phần xử lí.
## 7. Kế hoạch tuần tiếp theo
- Tìm hiểu thêm về ROS 2: Parameter, Launch File, QoS, TF2, rosbag2 và RViz2, ros path???
- Vẽ hình bằng các ros node như hình anh Nam gửi chứ không vẽ bằng md.
- Đọc code Traffic Light Recognition trong Autoware, tập trung vào 4 node Decompressor(xem coi có trong autoware không), Detector, Selector và Classifier.
- Dựng lại flow 4 node trên 1 luồng, auto làm như nào bên ra làm i như thế, đầu vào cho cả 2 khối (như hình anh Nam gửi - bản 2025)), đầu ra là traffic signal.
- Nhờ anh Nam gửi cho các hình đầu vào, tự xem thử coi có những input gì rồi nhờ các anh Nam tìm rồi gửi cho.
