# Ghi chép tuần 1
## 22/12/2026 
## Tổng quan Autoware 

Autoware là nền tảng phần mềm mã nguồn mở dành cho xe tự hành, được phát triển dựa trên ROS 2 để thực hiện các chức năng lái xe tự động.

### Kiến trúc tổng quan của Autoware

```mermaid
flowchart TD
  A["Sensors · Camera, LiDAR, radar, GNSS, IMU"] --> B["Sensing · Thu thập và tiền xử lý dữ liệu"]
  B --> C["Perception · Nhận thức môi trường"]
  B --> D["Localization · Định vị xe"]
  E["Map · Bản đồ"] --> D
  C & D & E --> F["Planning · Lập kế hoạch và tạo quỹ đạo"]
  F --> G["Control · Điều khiển xe"]
```


### Các cảm biến

| Cảm biến | Dữ liệu và vai trò |
|---|---|
| Camera | Cung cấp hình ảnh để các thuật toán xử lý ảnh hoặc AI nhận diện đối tượng. |
| LiDAR | Đo khoảng cách đến vật thể trong môi trường, tạo đám mây điểm (point cloud). |
| Radar | Đo khoảng cách và vận tốc tương đối, hỗ trợ theo dõi phương tiện đang di chuyển. |
| GNSS | Cung cấp vị trí địa lý của xe để xác định vị trí trên bản đồ. |
| IMU | Đo gia tốc và vận tốc góc để ước lượng cách xe di chuyển và xoay. |

### Vai trò của từng khối

- **Sensing** thu thập và tiền xử lý dữ liệu cảm biến.
- **Perception** phát hiện xe, người, vật cản và đèn giao thông từ dữ liệu cảm biến.
- **Localization** đối chiếu dữ liệu cảm biến với bản đồ, kết hợp GNSS và IMU để xác định vị trí xe.
- **Map** cung cấp thông tin về hình học đường, làn đường và quy tắc giao thông.
- **Planning** quyết định đi thẳng, dừng, chuyển làn hoặc tránh vật cản và tạo quỹ đạo phù hợp.
- **Control** tính toán góc lái và gia tốc để xe bám theo quỹ đạo do Planning tạo ra.

| Thành phần | Vai trò |
|---|---|
| ROS 2 | Khung phần mềm để xây dựng và kết nối các thành phần. |
| Autoware | Phần mềm thực hiện các chức năng lái tự động. |
| Automotive SoC | Nền tảng phần cứng thực thi phần mềm trên xe. |

## Perception

Perception là nhận thức môi trường. Với đèn giao thông, cần xác định vị trí đèn trên ảnh rồi nhận diện trạng thái đèn.

| Thành phần | Câu hỏi cần trả lời |
|---|---|
| Map-based Detector | Theo bản đồ, đèn có khả năng nằm ở đâu trên ảnh? |
| Fine Detector | Vị trí chính xác hơn của đèn trên ảnh là ở đâu? |
| Classifier | Đèn đang hiển thị tín hiệu gì? Xét màu sắc và hình dạng. |

### Pipeline

Đọc README của package để xác định đầu vào và đầu ra.

**Đầu vào**

- `Image` gồm `header` (thời gian, hệ tọa độ), `height`, `width`, `encoding` (định dạng pixel), `step` (số byte mỗi hàng) và `data` (dữ liệu pixel).
- `CameraInfo` chứa thông tin camera.
- Vector Map (Lanelet2) cho biết vị trí, ID, hình dạng, kích thước đèn và quan hệ giữa đèn với làn đường.
- Route là tuyến đường xe di chuyển, giúp chọn đèn cần quan tâm. Bản đồ và tuyến đường được xử lý trước.
- TF chuyển tọa độ từ hệ bản đồ sang hệ camera.

**Đầu ra**

- Traffic Signals gồm ID, màu, hình dạng và độ tin cậy.
- ROI (Region of Interest) là vùng ảnh cần quan tâm. Khung bao quanh đèn dùng để phân loại và trực quan hóa.
- Diagnostics giúp chẩn đoán tình trạng như ảnh quá sáng hoặc quá tối. Khi không xác định được tín hiệu, kết quả có thể là `unknown`.

### Luồng thuật toán trong tệp C++

```mermaid
flowchart TD
  A["Vector Map + Route + TF + CameraInfo"] --> B["Map-based Detector"]
  B --> C["Expected ROI · vùng dự kiến"]
  B --> D["Rough ROI · vùng rộng hơn"]
  E["Camera Image"] --> F["Whole Image Detector · YOLOX"]
  F --> G["Detected ROIs"]
  C & D & G --> H["Selector"]
  H --> I["Selected ROI"]
  I --> J["Car Classifier"]
  I --> K["Pedestrian Classifier"]
  J & K --> L["Category Merger"]
  L --> M["Recognition Result"]
  M --> N["Traffic Signals"]
  M --> O["ROIs · bounding boxes"]
  M --> P["Diagnostics"]
```

## Giao tiếp ROS 2 và thuật toán

`CMakeLists.txt` hướng dẫn quá trình build. Trong ví dụ này, hai tệp C++ được biên dịch thành các thư viện và liên kết với nhau.

### a. `traffic_light_recognition_node.cpp`

Node nhận dữ liệu, gửi kết quả qua topic và điều phối xử lý.

1. Khởi tạo node, đối tượng xử lý nhận diện, subscriber và publisher. Đăng ký callback và cấu hình đồng bộ.
2. **Subscriber** (dòng 149–150) nhận Image và CameraInfo. Map và Route được nhận riêng.
3. **Synchronization** ghép ảnh và thông tin camera vì hai topic riêng có thể đến ở các thời điểm khác nhau.
4. **Callback** (dòng 153–156) được đăng ký để xử lý khi ghép được một cặp Image và CameraInfo.
5. Gọi `run()` (dòng 211) để chuyển sang phần thuật toán.

### b. `traffic_light_recognition.cpp`

Xử lý theo sơ đồ trên rồi trả kết quả về node. Tại node (ghi chú dòng 212), nếu thất bại thì ghi cảnh báo và kết thúc callback. Nếu thành công thì publish đầu ra.

### C++ cần tìm hiểu thêm

`std::bind` liên kết hàm với các đối số để tạo đối tượng có thể gọi như hàm. `std::placeholders::_1` giữ chỗ cho đối số thứ nhất truyền vào khi gọi.

```cpp
auto f = std::bind(sum, 10, 20);
f();  // sum(10, 20)

auto g = std::bind(sum, 10, std::placeholders::_1);
g(20);  // sum(10, 20)
g(30);  // sum(10, 30)
```

- `std::unique_ptr` có quyền sở hữu duy nhất đối với tài nguyên. Tài nguyên được giải phóng khi chủ sở hữu hủy hoặc đặt lại con trỏ.
- `std::shared_ptr` cho phép nhiều con trỏ cùng sở hữu tài nguyên. Tài nguyên được giải phóng khi không còn chủ sở hữu.
## 23/12/2026
## Executor, QoS và đồng bộ 

### Executor và spin()

Executor chờ sự kiện và điều phối thực thi callback của subscription, timer, service và các thành phần khác. `rclcpp::spin(node)` đưa executor vào vòng lặp chờ và xử lý sự kiện của node.

Tạo node → đăng ký subscription → `spin()` → chờ sự kiện → có dữ liệu → thực thi callback → chờ tiếp.

- `SingleThreadedExecutor` thực thi callback tuần tự. Ví dụ `rclcpp::spin(node)`.
- `MultiThreadedExecutor` có thể thực thi nhiều callback đồng thời. Callback group quy định những callback nào được phép chạy đồng thời.

### QoS — Quality of Service

Các chính sách quy định cách publisher và subscriber truyền nhận dữ liệu.

| Chính sách | Các lựa chọn |
|---|---|
| Reliability | Reliable cố gắng bảo đảm truyền tin, ví dụ bản đồ. Best Effort có thể mất dữ liệu, ví dụ luồng camera. |
| History và Depth | Keep Last giữ N mẫu gần nhất, bỏ mẫu cũ nhất khi đầy. Keep All giữ các mẫu trong giới hạn tài nguyên. |
| Durability | Volatile nhận dữ liệu mới khi kết nối. Transient Local cho phép publisher giữ lại mẫu để subscriber tương thích kết nối sau có thể nhận. |

Trong Autoware, `SensorDataQoS` dùng Keep Last, độ sâu 5, Best Effort và Volatile cho dữ liệu cảm biến như Image, CameraInfo. Với Map và Route, Transient Local hữu ích khi node nhận diện khởi động sau lúc bản đồ được phát và cần nhận bản mới nhất.

### Sync

- `ExactTime` ghép hai message có timestamp giống nhau.
- `ApproximateTime` ghép các message có timestamp gần nhau. Ví dụ giới hạn chênh lệch 50 ms tương ứng `rclcpp::Duration::from_seconds(0.05)`.

### Luồng hoạt động của ROS 2 node nhận diện đèn

```mermaid
flowchart TD
  I["Image Subscriber · QoS"] --> S["Sync"]
  C["CameraInfo Subscriber · QoS"] --> S
  S --> B["sync_callback()"]
  B --> T["Kiểm tra TF"]
  V["Vector Map Subscriber"] --> R["Recognition Core"]
  U["Route Subscriber"] --> R
  T --> R
  R --> A["run()"]
  A --> M["Map-based Detector"]
  M --> Y["YOLOX Detector"]
  Y --> L["Selector"]
  L --> F["Classifier"]
  F --> G["Category Merger"]
  G --> P["Publisher"]
  P --> X["Traffic Signals"]
  P --> O["ROI"]
  P --> D["Diagnostics"]
```

Executor và `spin()` điều phối việc thực thi các callback trong node.

## Tần số 

- **FPS** là số khung hình mỗi giây.
- **Hz** là số lần một sự kiện xảy ra mỗi giây.
- Khi mỗi message ROS 2 chứa một khung hình camera, tốc độ ảnh nhận được tính theo FPS bằng tần số nhận message tính theo Hz.
## Tạo module
| Công cụ hoặc tệp | Vai trò |
|---|---|
| `colcon` | Điều phối build các package. |
| `ament_cmake` | Hỗ trợ xây dựng package ROS 2 bằng CMake. |
| CMake | Cấu hình quá trình build. |
| G++ | Biên dịch mã nguồn C++. |
| `package.xml` | Khai báo thông tin package và các dependency. |
| `rclcpp` | Thư viện lập trình ROS 2 bằng C++. |
| `std_msgs` | Các kiểu message cơ bản như chuỗi và số nguyên. |
| `CMakeLists.txt` | Khai báo cách biên dịch và liên kết chương trình. |

## V1 — traffic_light_publisher.cpp

- Kiểu message là `std_msgs::msg::String`.
- Kiểu publisher là `rclcpp::Publisher<std_msgs::msg::String>`. Phần trong dấu `<>` xác định kiểu dữ liệu gửi.
- `&TrafficLightPublisher::timer_callback` lấy con trỏ tới hàm thành viên. `this` trỏ tới đối tượng hiện tại.

```cpp
std::bind(&TrafficLightPublisher::timer_callback, this);
```

Đoạn trên gắn hàm callback với đối tượng hiện tại để timer có thể gọi sau.

| Ký hiệu | Ý nghĩa |
|---|---|
| `size_t` | Kiểu số nguyên không dấu thường dùng cho kích thước và chỉ số. |
| `->` | Truy cập thành viên của đối tượng thông qua con trỏ. |
| `publish(msg)` | Hàm của publisher để gửi message. |
| `RCLCPP_INFO` | Macro ghi log có sẵn trong rclcpp. |
| `argc` | Số đối số dòng lệnh, tính cả tên chương trình. |
| `argv` | Mảng chứa các đối số dòng lệnh. |

```mermaid
flowchart TD
  A["main()"] --> B["rclcpp::init()"] --> C["std::make_shared()"]
  C --> D["Constructor"] --> E["Khởi tạo publisher"] --> F["Tạo timer 1 giây"]
  F --> G["rclcpp::spin()"] --> H{"Sự kiện?"}
  H -->|Timer đến hạn| I["timer_callback()"]
  I --> J["Tạo message và gán trạng thái đèn"]
  J --> K["publish(msg)"] --> L["In log"] --> M["Cập nhật index"] --> H
  H -->|Ctrl + C| N["Shutdown"] --> O["Kết thúc"]
```

## V1 — traffic_light_subscriber.cpp

`ConstSharedPtr` là con trỏ thông minh giữ message và chỉ cho phép đọc nội dung thông qua con trỏ này.

```mermaid
flowchart TD
  A["main()"] --> B["rclcpp::init()"] --> C["std::make_shared()"]
  C --> D["Constructor"] --> E["create_subscription() và đăng ký topic_callback()"]
  E --> F["rclcpp::spin()"] --> G{"Sự kiện?"}
  G -->|Có message| H["topic_callback(msg)"] --> I{"Đọc msg->data"}
  I -->|red| R["STOP"]
  I -->|green| V["GO"]
  I -->|yellow| Y["CAUTION"]
  I -->|Khác| U["UNKNOWN"]
  R & V & Y & U --> L["In log"] --> G
  G -->|Ctrl + C| J["Shutdown"] --> K["Kết thúc"]
```

## OpenCV và cv_bridge


### Dữ liệu ảnh

OpenCV thường dùng thứ tự màu BGR (Blue, Green, Red). Hàng `row` ứng với y, cột `col` ứng với x. Ví dụ độ phân giải 640 × 380 và 320 × 240.

Với ảnh BGR 8 bit mỗi kênh ở 30 FPS, lượng dữ liệu ảnh thô mỗi giây bằng chiều rộng × chiều cao × 3 × 30 byte, nếu không có phần đệm cuối hàng.


### cv::Mat và pixel

`cv::Mat` là lớp biểu diễn dữ liệu dạng ma trận, ví dụ ảnh. Header chứa thông tin số hàng, số cột, kiểu dữ liệu, số kênh, bước hàng (`step`) và con trỏ tới vùng dữ liệu ảnh.

```cpp
frame.at<unsigned char>(y, x);  // Anh xam 8 bit
frame.at<cv::Vec3b>(y, x);      // Anh mau BGR 8 bit
```

`unsigned char` lưu giá trị từ 0 đến 255. `cv::Vec3b` gồm ba phần tử kiểu `unsigned char`, tương ứng B, G, R.

| Cách sao chép | Ví dụ | Kết quả |
|---|---|---|
| Shallow copy | `B = A;` | Dùng chung vùng dữ liệu. Sửa pixel qua A thì B cũng thấy thay đổi. |
| Deep copy | `B = A.clone();` | Tạo ảnh độc lập, cần thêm bộ nhớ cho bản sao. |

### ROI và bounding box

ROI giúp giảm số pixel cần xử lý, tiết kiệm tài nguyên và thời gian. Loại bỏ vùng không liên quan cũng giúp hạn chế nhận nhầm.

```cpp
cv::Rect roi(x, y, width, height);
cv::rectangle(frame, roi, cv::Scalar(0, 0, 255), 2);
```

`cv::Rect` biểu diễn hình chữ nhật với góc trên bên trái `(x, y)`, chiều rộng và chiều cao. `cv::rectangle` vẽ khung lên ảnh `frame`. `cv::Scalar` biểu diễn màu, còn `2` là độ dày đường viền tính bằng pixel.

### Encoding và chuyển đổi dữ liệu

`CV_8UC3` là kiểu dữ liệu ảnh 8 bit không dấu, 3 kênh. Encoding `bgr8` cho biết thêm thứ tự kênh. `frame_id` xác định hệ tọa độ. Thư viện `cv_bridge` chuyển đổi giữa OpenCV và ROS 2.

**OpenCV → ROS 2 để publish**

```cpp
auto msg = cv_bridge::CvImage(header, "bgr8", frame).toImageMsg();
publisher_->publish(*msg);
```

`header` chứa timestamp và `frame_id`. `CvImage` giữ header, encoding và ảnh OpenCV. `toImageMsg()` trả về con trỏ thông minh tới message ảnh. `*msg` truy cập đối tượng message mà con trỏ giữ.

**ROS 2 → OpenCV khi subscriber nhận ảnh**

```cpp
auto cv_ptr = cv_bridge::toCvCopy(msg, "bgr8");
```

- `toCvCopy()` tạo bản sao để có thể chỉnh sửa ảnh hoặc vẽ bounding box.
- `toCvShare()` cho phép đọc ảnh và chia sẻ bộ nhớ khi encoding phù hợp. Dùng để hiển thị, đọc pixel hoặc phân tích màu.

##  V2 — image_publisher.cpp

```mermaid
flowchart TD
  A["main()"] --> B["rclcpp::init()"] --> C["std::make_shared()"]
  C --> D["Constructor"] --> E["Khởi tạo publisher"] --> F["Khởi tạo timer"]
  F --> G["In thông báo khởi động"] --> H["spin()"] --> I{"Sự kiện?"}
  I -->|Timer đến hạn| J["Lấy đường dẫn ảnh"]
  J --> K["cv::imread()"] --> L{"frame.empty()?"}
  L -->|Có| M["Tăng index"]
  L -->|Không| N["Tạo header"] --> O["Gán stamp và frame_id"]
  O --> P["cv_bridge::CvImage · toImageMsg()"]
  P --> Q["publish()"]
  Q --> T["Topic /camera/image_raw"]
  Q --> R["RCLCPP_INFO()"] --> M
  M --> I
  I -->|Ctrl + C| S["Shutdown và kết thúc"]
```

## V2 — image_subscriber.cpp

```mermaid
flowchart TD
  A["main()"] --> B["rclcpp::init()"] --> C["std::make_shared()"]
  C --> D["Constructor · khởi tạo node"]
  D --> E["Tạo subscription và đăng ký image_callback()"]
  E --> F["RCLCPP_INFO()"] --> G["spin()"] --> H{"Sự kiện?"}
  H -->|Có Image message| I["Nhận msg"] --> J["cv_bridge::toCvCopy()"]
  J -->|Lỗi chuyển đổi| K["catch và RCLCPP_ERROR()"] --> H
  J -->|Thành công| L["cv::Mat frame"] --> M{"frame.empty()?"}
  M -->|Có| H
  M -->|Không| N["RCLCPP_INFO()"] --> O["cv::imshow()"]
  O --> P["cv::waitKey(1)"] --> H
  H -->|Ctrl + C| Q["cv::destroyAllWindows()"] --> R["Shutdown và kết thúc"]
```

##  Phân loại màu bằng HSV

| Kênh | Ý nghĩa |
|---|---|
| H · Hue | Sắc màu. Đại lượng tuần hoàn trên vòng màu. |
| S · Saturation | Độ bão hòa, màu đậm hay nhạt. |
| V · Value | Độ sáng, sáng hay tối. |

| Màu | Khoảng H |
|---|---|
| Đỏ | 0–10 và 170–179 |
| Vàng | 20–35 |
| Xanh lá | 40–90 |

### Chuyển không gian màu và phân ngưỡng

`cv::cvtColor()` chuyển không gian màu. `cv::inRange()` kiểm tra từng pixel theo ngưỡng dưới và ngưỡng trên.

```cpp
cv::cvtColor(roi, hsv, cv::COLOR_BGR2HSV);
cv::inRange(hsv, cv::Scalar(0, 100, 100),
            cv::Scalar(10, 255, 255), red_mask1);
```

Với ngưỡng đỏ thứ nhất, pixel phải đồng thời thỏa mãn 0 ≤ H ≤ 10, 100 ≤ S ≤ 255 và 100 ≤ V ≤ 255. Nếu thỏa cả ba điều kiện, pixel trên mask bằng 255 (trắng), ngược lại bằng 0 (đen).

Màu đỏ nằm ở cả đầu và cuối miền Hue nên cần hai mask. Gộp hai mask rồi đếm số pixel khác 0.

```cpp
cv::bitwise_or(red_mask1, red_mask2, red_mask);
int red_pixels = cv::countNonZero(red_mask);
```
## V3 — traffic_light_classifier_node.cpp
| Tệp | Vai trò |
|---|---|
| `traffic_light_classifier.hpp` | Khai báo class, biến và phương thức. |
| `traffic_light_classifier.cpp` | Triển khai thuật toán xử lý ảnh. |
| `traffic_light_classifier_node.cpp` | Giao tiếp ROS 2 và gọi thuật toán. |

### Ghi kết quả lên ảnh

```cpp
cv::putText(frame, result, cv::Point(270, 30),
            cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(255, 255, 255), 2);
```

Ghi nội dung `result` lên ảnh `frame` tại điểm (270, 30), dùng phông Hershey Simplex, tỉ lệ chữ 0,8, màu trắng và độ dày nét 2 pixel.



```mermaid
flowchart TD
  A["main()"] --> B["rclcpp::init()"] --> C["std::make_shared()"]
  C --> D["Khởi tạo lớp cơ sở Node và thành viên classifier_"]
  D --> E["Constructor · tạo subscription và đăng ký image_callback()"]
  E --> F["Khởi tạo publisher"] --> G["RCLCPP_INFO()"] --> H["spin()"]
  H --> I{"Sự kiện?"}
  T["/camera/image_raw"] --> J["image_callback(msg)"]
  I -->|Có ảnh| J
  J --> K["cv_bridge · ROS 2 sang OpenCV"]
  K -->|Lỗi chuyển đổi| L["catch và RCLCPP_ERROR()"] --> I
  K -->|Thành công| M["cv::Mat frame"] --> N["classifier_.classify(frame)"]
  N --> O["result"] --> P["status_msg.data = result"] --> Q["publish(status_msg)"]
  Q --> U["/traffic_light/status"]
  Q --> R["RCLCPP_INFO()"] --> S{"frame.empty()?"}
  S -->|Có| I
  S -->|Không| V["Vẽ khung ROI"] --> W["cv::putText()"]
  W --> X["cv::imshow()"] --> Y["cv::waitKey(1)"] --> I
  I -->|Ctrl + C| Z["Đóng cửa sổ và kết thúc"]
```

## Sơ đồ tổng hợp V2 → V3 → V1

```mermaid
flowchart TD
  subgraph IN["Đầu vào · dữ liệu mô phỏng"]
    G["green.png"]
    R["red.png"]
    Y["yellow.png"]
    U["unknown.png"]
  end
  subgraph V2["V2 · Image Publisher"]
    T["Timer 1 giây"] --> A["cv::imread()"]
    A --> B["cv::Mat frame"] --> C["Header và timestamp"]
    C --> D["cv_bridge::CvImage"] --> E["toImageMsg()"] --> F["publish()"]
  end
  G & R & Y & U --> A
  F --> IMG["/camera/image_raw"]
  IMG --> J
  subgraph V3["V3 · Traffic Light Classifier Node"]
    J["image_callback()"] --> K["cv_bridge::toCvCopy()"] --> L["cv::Mat frame"]
    subgraph ALG["Traffic Light Classifier"]
      M["Kiểm tra ảnh và ROI"] --> N["Cắt ROI"] --> O["BGR sang HSV"]
      O --> P["Phân ngưỡng màu"] --> Q["Mask nhị phân"]
      Q --> S["Đếm pixel"] --> W["Phân loại"]
    end
    L --> M
    W --> X["std::string result"]
    X --> DRAW["Vẽ ROI và kết quả"] --> SHOW["cv::imshow()"]
    X --> MSG["std_msgs::msg::String"] --> PUB["publish()"]
  end
  PUB --> STATUS["/traffic_light/status"]
  STATUS --> CB
  subgraph V1["V1 · Traffic Light Subscriber"]
    CB["topic_callback()"] --> CHECK{"msg->data?"}
    CHECK -->|green| GO["GO"]
    CHECK -->|red| STOP["STOP"]
    CHECK -->|yellow| CAU["CAUTION"]
    CHECK -->|unknown| UNK["UNKNOWN"]
  end
  style V2 fill:#e7f4ff,stroke:#4594c5
  style V3 fill:#e9f6eb,stroke:#62a474
  style ALG fill:#fff8df,stroke:#d4aa39
  style V1 fill:#f6ebfa,stroke:#a771ba
  style GO fill:#d2edcb
  style STOP fill:#ffd6d6
  style CAU fill:#fff1b7
  style UNK fill:#e4e7eb
```

