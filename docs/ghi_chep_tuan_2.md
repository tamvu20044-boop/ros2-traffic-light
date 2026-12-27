
# Plan đọc source code - 26-12-2026 

| Phần | Nội dung | 
|---|---|
| 1 | Tổng quan kiến trúc và Launch File | 
| 2 | Message, Topic và cấu trúc dữ liệu | 
| 3 | Image Decompressor | 
| 4 | Map-based Detector | 
| 5 | Fine Detector | 
| 6 | Traffic Light Classifier | 
| 7 | Input/Output và Rosbag |
| 8 | Docker và phương án triển khai |
| 9 | Dependencies, Build và ROS 2 Launch |
| 10 | ONNX, CUDA và TensorRT |
| 11 | Đánh giá và tối ưu hiệu năng |
| 12 | Tổng hợp nội dung trao đổi với mentor |
# Phần 1 - Tổng quan kiến trúc và Launch File
## Tổng hợp Input và Output

| Node | Input | Output |
|---|---|---|
| Decompressor | Compressed Image | Raw Image |
| Map-based Detector | Map, CameraInfo, TF, Route tùy chọn | Expected ROI, Rough ROI |
| Fine Detector | Raw Image, Expected ROI, Rough ROI | Detected ROI |
| Car Classifier | Raw Image, Detected ROI | Car Traffic Signals |
| Pedestrian Classifier | Raw Image, Detected ROI | Pedestrian Traffic Signals |
# Phần 2 - Message, Topic và cấu trúc dữ liệu
### Tổng hợp các Message 

| STT | Message | Chức năng |
|---|---|---|
| 1 | `CompressedImage` | Chứa dữ liệu ảnh nén |
| 2 | `Image` | Chứa dữ liệu ảnh chưa nén (Raw Image) |
| 3 | `CameraInfo` | Chứa thông số camera phục vụ phép chiếu |
| 4 | `LaneletMapBin` | Chứa dữ liệu bản đồ dữ liệu Lanelet2 đã được tự động hóa tuần tự dưới dạng nhị phân |
| 5 | `LaneletRoute` | Chứa tuyến đường xe, giúp lựa chọn đèn liên quan đến tuyến đường |
| 6 | `TrafficLightRoi` | Mô tả vị trí vùng ảnh, ID và loại đèn |
| 7 | `TrafficLightRoiArray` | Chứa danh sách các ROI |
| 8 | `TrafficLightElement` | Mô tả màu sắc, hình dạng, trạng thái và độ tin cậy của tín hiệu |
| 9 | `TrafficLight` | Chứa các phần tử tín hiệu của một cụm đèn (nhiều Element) |
| 10 | `TrafficLightArray` | Chứa kết quả nhận diện của nhiều cụm đèn |
## Bảng tổng hợp Input và Output Messsage
| Node | Input Message | Output Message |
|---|---|---|
| Image Decompressor | `CompressedImage` | `Image` |
| Map-based Detector | `LaneletMapBin`, `CameraInfo`, `LaneletRoute`, TF | `TrafficLightRoiArray` × 2 |
| Fine Detector | `Image`, `TrafficLightRoiArray` × 2 | `TrafficLightRoiArray` |
| Car Classifier | `Image`, `TrafficLightRoiArray` | `TrafficLightArray` |
| Pedestrian Classifier | `Image`, `TrafficLightRoiArray` | `TrafficLightArray` |
# Phần 3 - IMAGE DECOMPRESSOR
**ROS Parameter** cho phép cấu hình các thông số hoạt động của Node từ bên ngoài source code. 
- Trong Image Decompressor, tham số encoding được khai báo trong *YAML*, nạp thông qua *Launch File* và lưu vào biến thành viên encoding_ để xác định định dạng ảnh đầu ra.
- Sau này khi tối ưu Fine Detector và Classifier, chúng ta cũng sẽ sử dụng cơ chế này để thay đổi **confidence threshold, NMS threshold, đường dẫn model** và các ngưỡng phân loại mà không phải sửa thuật toán C++ mỗi lần thử nghiệm.

**Component** là Node được đóng gói dưới dạng thư viện có thể nạp khi chạy.
- **Component Container** cho phép nhiều Node chạy chung một Process. Không phải viết main cho từng node.
- RCLCPP_COMPONENTS_REGISTER_NODE() đăng ký class để ROS 2 có thể tạo đối tượng khi nạp Component.
- Khi constructor khởi tạo node, **NodeOptions** cho phép truyền các cấu hình từ bên ngoài vào khi khởi tạo Node.

***image_transport_decompressor_node.cpp***.
File này thực hiện 5 công việc:
1. Khởi tạo Node ROS 2.
2. Đọc tham số cấu hình.
3. Tạo Subscriber nhận ảnh nén.
4. Gọi hàm giải nén khi nhận ảnh.
5. Publish ảnh đã giải nén.

***image_transport_decompressor.cpp*** Đây là file thực hiện thuật toán giải nén ảnh.
1. Nhận ảnh nén.
2. Sao chép Header, giữ nguyên timestamp và frame ID của ảnh đầu vào để phục vụ quá trình đồng bộ dữ liệu với các Node phía sau.
3. Giải mã dữ liệu bằng OpenCV.
4. Kiểm tra ảnh sau giải nén.
5. Xác định encoding.
6. Chuyển đổi thứ tự kênh màu nếu cần.
7. Chuyển thành ROS Image Message qua cv_bridge.
8. Trả kết quả.
# PHẦN 4 — Traffic Light Map-based Detector
Map-based Detector sử dụng thông tin vị trí đèn giao thông trên bản đồ, vị trí camera và thông số camera để cung cấp vị trí dự kiến của đèn.
- 3 Pub: Vector Map (bản đồ), Route (tuyến đường), CameraInfo (thông số camera). Ngoài ra, TF Listener đảm nhiệm việc tiếp nhận TF. Trong Map-based Detector, TF giúp xác định vị trí và hướng của camera so với bản đồ tại thời điểm chụp ảnh.
- 3 Sub: Rough ROI (vùng tìm kiếm), Expected ROI (vùng dự kiến), Debug Markers (trực quan hóa trên RViz).

***A. traffic_light_map_based_detector_node.cpp***:
file này chịu trách nhiệm giao tiếp giữa ROS 2 và thuật toán Map-based Detector, tiếp nhận dữ liệu đầu vào, quản lý TF, gọi thuật toán xử lý và publish kết quả, thứ tự:

- Khởi tạo Node và khai báo Parameter.
- Khởi tạo TF Buffer và TF Listener.
- Khởi tạo 3 Subscriber và 3 Publisher.
- Đăng ký và xử lý các Callback.
- Gọi thuật toán `detect()` và publish kết quả.
- Đăng ký Node thành ROS 2 Component.

| Hàm | Chức năng |
|---|---|
| `MapBasedDetector()` | Khởi tạo Node và các thành phần liên quan |
| `map_callback()` | Nhận bản đồ và khởi tạo Detector |
| `route_callback()` | Cập nhật tuyến đường và các đèn liên quan |
| `camera_info_callback()` | Kiểm tra TF, gọi `detect()` và publish kết quả |

***B. traffic_light_map_based_detector.cpp***
: thực hiện thuật toán xác định vị trí dự kiến của đèn giao thông dựa trên bản đồ và thông tin hình học.

Quá trình xử lý gồm:
- set_map() chuyển đổi bản đồ Lanelet2, trích xuất danh sách đèn và xây dựng Routing Graph.
- set_route() xác định các đèn giao thông liên quan đến tuyến đường và khu vực người đi bộ giao cắt.
- select_target_traffic_lights() lựa chọn danh sách đèn theo Route hoặc toàn bộ bản đồ khi chưa có Route.
- fetch_tf_map2camera_samples() thu thập các mẫu TF theo thời gian với khoảng lấy mẫu 10 ms.
- PinholeCameraModel thiết lập mô hình camera từ CameraInfo.
- get_visible_traffic_lights() lọc đèn theo thuộc tính, khoảng cách, hướng và vị trí trong khung hình.
- get_traffic_light_roi() tính Expected ROI và Rough ROI.
- detect() tổng hợp kết quả và trả về cho Node để publish.

Map-based Detector thực hiện dự đoán vị trí đèn bằng hình học. Việc xác nhận vị trí thực tế của đèn trên ảnh được thực hiện ở Fine Detector.

```mermaid
flowchart TD
    A[Vector Map] --> B["set_map()"]
    C[Route] --> D["set_route()"]

    B --> E[Danh sách toàn bộ đèn]
    D --> F[Danh sách đèn theo Route]

    E --> G["select_target_traffic_lights()"]
    F --> G

    H[CameraInfo] --> I[Khởi tạo Camera Model]
    H --> K[Lấy các mẫu TF]
    J[TF Buffer] --> K

    G --> L["get_visible_traffic_lights()"]
    I --> L
    K --> L

    L --> M[Danh sách đèn có khả năng nhìn thấy]

    M --> N[Tính Expected ROI]
    M --> O[Tính Rough ROI]
    M --> P[Debug Markers]

    N --> Q[DetectionResult]
    O --> Q
    P --> Q

    Q --> R[Trả kết quả cho Node]

    style L fill:#fff2cc,stroke:#d6b656,color:#333
    style N fill:#dae8fc,stroke:#6c8ebf,color:#333
    style O fill:#dae8fc,stroke:#6c8ebf,color:#333
    style Q fill:#d5e8d4,stroke:#82b366,color:#333
```    

Cụ thể  get_visible_traffic_lights()- thuật toán lựa chọn đèn có khả năng nhìn thấy:

```mermaid
flowchart TD
    A[Danh sách đèn mục tiêu] --> B[Duyệt từng đèn]

    B --> C{Subtype hợp lệ?}

    C -- Có --> D[Chọn ngưỡng góc theo loại đèn]
    C -- Không --> X[Bỏ qua đèn]

    D --> E[Duyệt từng mẫu TF]
    E --> F{Khoảng cách hợp lệ?}

    F -- Có --> G{Hướng mặt đèn phù hợp?}
    G -- Có --> H{Đèn nằm trong khung hình?}

    F -- Không --> I{Còn mẫu TF?}
    G -- Không --> I
    H -- Không --> I

    I -- Có --> E
    I -- Không --> X

    H -- Có --> J[Lưu vào visible_traffic_lights]

    J --> K{Còn đèn cần xét?}
    X --> K

    K -- Có --> B
    K -- Không --> L[Return visible_traffic_lights]

    style J fill:#d5e8d4,stroke:#82b366,color:#333
    style X fill:#f8cecc,stroke:#b85450,color:#333
    style L fill:#dae8fc,stroke:#6c8ebf,color:#333
```
Nguyên lý: Duyệt từng đèn và kiểm tra điều kiện về loại đèn, khoảng cách, hướng quan sát và phạm vi ảnh. Chỉ cần một mẫu TF thỏa mãn tất cả điều kiện thì đèn được lưu vào visible_traffic_lights.

*Ví dụ xuyên suốt thuật toán:*
| Giai đoạn | Lọc cái gì? | Còn lại |
|---|---|---:|
| Toàn bộ bản đồ | Lấy tất cả đèn giao thông trên bản đồ. | 1.000 |
| Lọc theo Route | Loại những đèn không liên quan đến tuyến đường xe dự kiến đi. | 50 |
| Lọc theo thuộc tính | Loại những đối tượng có thuộc tính `subtype = solid`. | 48 |
| Lọc theo khoảng cách | Loại những đèn nằm quá xa camera, vượt `max_detection_range`. | 15 |
| Lọc theo hướng | Loại những đèn quay mặt sai hướng so với camera, vượt góc cho phép. | 7 |
| Lọc theo khung hình | Loại những đèn khi chiếu lên ảnh nằm ngoài khung hình camera theo điều kiện kiểm tra của code. | 4 |
| Tính thành công cả hai ROI | Chỉ giữ những đèn tính được cả Expected ROI và Rough ROI hợp lệ. | 3 |

**C. Phép chiếu từ tọa độ 3D sang 2D**: sử dụng thông tin bản đồ Lanelet2, TF và CameraInfo để xác định vị trí đèn giao thông trên mặt phẳng ảnh. Quá trình xử lý gồm:

1. Lấy tọa độ 3D của đèn giao thông trên bản đồ.
2. Sử dụng TF2 để chuyển tọa độ từ Map Frame sang Camera Optical Frame (3D->3D) code trong file *traffic_light_map_based_detector.cpp*.
3. Khởi tạo Pinhole Camera Model từ CameraInfo.
4. Sử dụng `project3dToPixel()` để chiếu điểm 3D lên ảnh 2D đã hiệu chỉnh code trong file *traffic_light_map_based_detector_process.cpp.*
5. Sử dụng `unrectifyPoint()` để chuyển về tọa độ ảnh gốc.
6. Giới hạn các tọa độ cần thiết trong phạm vi ảnh khi tính ROI.

Hai công thức chiếu cơ bản với camera đơn giản:

$$
u = f_x \frac{X_c}{Z_c} + c_x
$$

$$
v = f_y \frac{Y_c}{Z_c} + c_y
$$

TF cung cấp thông tin vị trí và hướng camera. CameraInfo cung cấp thông tin hiệu chuẩn và mô hình chiếu.

Sai số bản đồ, TF, CameraInfo và timestamp đều có thể ảnh hưởng đến độ chính xác của ROI.

**D. Expected ROI và Rough ROI**

Map-based Detector tạo hai loại ROI cho mỗi đèn giao thông hợp lệ trên bản đồ.

1. Expected ROI – Vùng vị trí dự kiến: Cung cấp vị trí và kích thước dự kiến của đèn giao thông trên ảnh camera để làm cơ sở tham chiếu khi xác định đèn thực tế.

- Sử dụng một mẫu TF gần timestamp camera nhất.
- Các Parameter Vibration Margin được đặt bằng 0.
- Biểu diễn vị trí đèn theo phép chiếu hình học.
- Hỗ trợ đối chiếu kết quả Detection với đèn tương ứng trên bản đồ.
- Hỗ trợ phân biệt các đèn khi có nhiều đèn giao thông xuất hiện gần nhau.

2. Rough ROI – Vùng tìm kiếm mở rộng: Cung cấp vùng tìm kiếm đủ rộng để Fine Detector có thể phát hiện đèn giao thông ngay cả khi vị trí dự kiến bị sai lệch.

- Sử dụng nhiều mẫu TF trong khoảng thời gian cấu hình.
- Xét đến sai lệch vị trí, góc quay và rung động.
- Mở rộng vùng tìm kiếm để hạn chế bỏ sót đèn.
- Giúp Fine Detector tập trung xử lý vùng ảnh có khả năng chứa đèn.

##### 3. Các hàm quan trọng

| Hàm | Áp dụng cho | Chức năng |
|---|---|---|
| `find_closest_transform()` | Expected ROI | Chọn mẫu TF gần timestamp camera nhất |
| `make_expect_roi_config()` | Expected ROI | Đặt các tham số rung động về 0 để tính vị trí dự kiến |
| `get_vibration_margin()` | Cả hai | Tính khoảng mở rộng trong không gian 3D, bằng 0 đối với Expected ROI |
| `project_traffic_light_to_roi()` | Cả hai | Chiếu tọa độ 3D của đèn thành ROI trên ảnh 2D với một mẫu TF |
| `get_traffic_light_roi()` | Cả hai | Tính ROI dựa trên các mẫu TF và cấu hình tương ứng |
| `compute_bounding_roi()` | Cả hai, chủ yếu Rough ROI | Tìm hình chữ nhật bao quanh các ROI được tạo từ các mẫu TF |
# PHẦN 5 - FINE DETECTOR — YOLOX

**Fine Detector** là thành phần sử dụng mô hình YOLOX-s để xác định vị trí đèn giao thông trên ảnh camera dựa trên vùng tìm kiếm do Map-based Detector cung cấp.
 Mô hình được fine-tune trên khoảng 17.000 ảnh đèn giao thông tại Nhật Bản của TIER IV và sử dụng TensorRT để thực hiện inference trên GPU NVIDIA.

 Fine Detector chịu trách nhiệm xác định vị trí cụm đèn trên ảnh. Việc nhận diện màu sắc, hình dạng và trạng thái tín hiệu được thực hiện bởi Car Classifier và Pedestrian Classifier.


**Đầu vào:**
- Camera Image.
- Rough ROI Array.
- Expected ROI Array.

**Quá trình xử lý**
1. Đồng bộ các message đầu vào.
2. Chuyển đổi ảnh ROS 2 sang OpenCV.
3. Chuẩn bị vùng tìm kiếm từ Rough ROI.
4. Thực hiện YOLOX Inference.
5. Hậu xử lý kết quả Detection.
6. Đối chiếu Detection với Expected ROI và xác định ID tương ứng.
7. Publish danh sách Fine ROI.
   
**Đầu ra**
- TrafficLightRoiArray chứa vị trí, kích thước, ID và loại đèn giao thông.
- Những đèn không có Detection phù hợp có thể được giữ lại ID với kích thước ROI bằng 0.

**A. traffic_light_fine_detector_node.cpp** chịu trách nhiệm giao tiếp ROS 2, quản lý mô hình YOLOX, điều phối quá trình Detection và xuất kết quả Fine ROI.

Hàm `callback()` được gọi khi Image, Rough ROI và Expected ROI được đồng bộ thành công.

| Bước | Hàm hoặc biến | Chức năng |
|---|---|---|
| 1 | `rosMsg2CvMat()` | Chuyển ảnh ROS 2 sang OpenCV định dạng BGR8 |
| 2 | `id2expectRoi` | Lưu Expected ROI tương ứng với ID đèn |
| 3 | `rois` | Chuẩn bị các vùng tìm kiếm từ Rough ROI |
| 4 | `batch_size_` | Gom các ROI thành từng nhóm để Inference |
| 5 | `doMultiScaleInference()` | Thực hiện phát hiện đèn bằng YOLOX |
| 6 | `score_thresh_` | Loại bỏ Detection có độ tin cậy thấp |
| 7 | `id2detections` | Lưu các Detection theo ID và tọa độ ảnh gốc |
| 8 | `detectionMatch()` | Đối chiếu Detection với Expected ROI |
| 9 | `output_roi_pub_` | Publish Fine ROI |
| 10 | `exe_time_pub_` | Publish thời gian thực thi tính bằng ms |

Hàm callback() chỉ được gọi khi ba dữ liệu đầu vào gồm Camera Image, Rough ROI và Expected ROI được đồng bộ thành công.

**Đồng bộ Image, Rough ROI và Expected ROI** Fine Detector sử dụng thư viện `message_filters` của ROS 2 để đồng bộ ba message đầu vào dựa trên `header.stamp` trước khi thực hiện Detection.

Hai phương pháp đồng bộ được hỗ trợ:

- **ExactTime:** Yêu cầu các message có timestamp giống nhau.
- **ApproximateTime:** Cho phép ghép các message có timestamp gần nhau theo chính sách đồng bộ.

Cấu hình mặc định của package:

```yaml
approximate_sync: false
```

Fine Detector sử dụng **ExactTime** với kích thước hàng đợi đồng bộ bằng 10.

Quá trình xử lý của đồng bộ:

1. Subscriber tiếp nhận Image, Rough ROI và Expected ROI.
2. Synchronizer lưu và đối chiếu timestamp của các message.
3. Khi ghép thành công, bộ đồng bộ gọi `callback()` thông qua `registerCallback()` và `std::bind()`.
4. Fine Detector thực hiện YOLOX Inference và Detection Matching.
5. Fine ROI được publish với Header kế thừa từ Rough ROI.

**Mối liên hệ với Map-based Detector:**

- Map-based Detector sao chép Header của CameraInfo sang Rough ROI và Expected ROI.
- Sau khi thực hiện Detection, Fine Detector tiếp tục kế thừa Header từ Rough ROI.
- Điều này giúp duy trì timestamp xuyên suốt quá trình xử lý và phục vụ đồng bộ dữ liệu tại Classifier.
### B. Tổng quan mô hình YOLOX

YOLOX là mô hình Object Detection thuộc họ YOLO, sử dụng mạng CNN để xác định vị trí và loại đối tượng trên ảnh.

Trong Autoware, Fine Detector sử dụng YOLOX-s được fine-tune trên khoảng 17.000 ảnh đèn giao thông tại Nhật Bản của TIER IV. Mô hình được triển khai thông qua ONNX, TensorRT và CUDA.


Kiến trúc YOLOX bao gồm ba thành phần chính.

| Thành phần | Kiến trúc | Chức năng |
|---|---|---|
| Backbone | CSPDarknet | Trích xuất đặc trưng hình ảnh |
| Neck | PAFPN | Kết hợp đặc trưng ở nhiều tỷ lệ |
| Head | Decoupled Head | Dự đoán Bounding Box, Objectness và Classification |

**Backbone — CSPDarknet**

Backbone sử dụng các lớp Convolution và các khối CSP để trích xuất đặc trưng từ ảnh đầu vào.

Các tầng đầu học những đặc trưng cơ bản như cạnh, đường thẳng và màu sắc. Các tầng sâu hơn học những đặc trưng phức tạp liên quan đến hình dạng và cấu trúc đối tượng.

Đầu ra của Backbone là các Feature Map có độ phân giải khác nhau.

**Neck — PAFPN**

Neck kết hợp thông tin từ nhiều Feature Map nhằm cải thiện khả năng phát hiện đối tượng ở các kích thước khác nhau.

YOLOX tiêu chuẩn sử dụng ba mức Stride.

| Feature Map | Stride | Kích thước với Input 640x640 |
|---|---:|---|
| P3 | 8 | 80x80 |
| P4 | 16 | 40x40 |
| P5 | 32 | 20x20 |

Multi-scale Detection đặc biệt quan trọng đối với bài toán đèn giao thông vì kích thước đèn trên ảnh thay đổi theo khoảng cách giữa xe và đèn.

**Decoupled Head**

YOLOX tách riêng nhánh Classification và Bounding Box Regression nhằm cho phép các nhánh học đặc trưng phù hợp với từng nhiệm vụ.

Ba nhóm đầu ra chính:

- **Classification:** Xác định loại đối tượng.
- **Bounding Box Regression:** Xác định vị trí và kích thước đối tượng.
- **Objectness:** Đánh giá khả năng tồn tại đối tượng tại vị trí dự đoán.

Classification của YOLOX phục vụ phân loại đối tượng Detection. Việc xác định màu sắc và trạng thái đèn được thực hiện bởi Traffic Light Classifier phía sau.

**Anchor-free**
 YOLOX sử dụng cơ chế Anchor-free, dự đoán Bounding Box dựa trên các vị trí lưới đặc trưng mà không cần khai báo trước kích thước Anchor Box.

Công thức giải mã Bounding Box:

- x = (tx + gx) × stride
- y = (ty + gy) × stride
- w = exp(tw) × stride
- h = exp(th) × stride

Trong đó `(gx, gy)` là tọa độ ô lưới và `(tx, ty, tw, th)` là các giá trị dự đoán của mạng.

**Output của YOLOX**

Mỗi dự đoán sau khi giải mã bao gồm:

- Tọa độ tâm Bounding Box `(x, y)`.
- Chiều rộng và chiều cao `(w, h)`.
- Objectness Score.
- Class Score.

**Confidence Score và NMS**

Confidence Score được tính bằng tích của Objectness Score và Class Score trong hậu xử lý YOLOX tiêu chuẩn.

**Score = Objectness × Class Score**

Các Detection có điểm thấp hơn Confidence Threshold sẽ bị loại.

NMS (Non-Maximum Suppression) sử dụng mức độ chồng lấp IoU để loại bỏ các Bounding Box trùng lặp và giữ lại những Detection phù hợp.

**IoU = Diện tích giao / Diện tích hợp**

Sau quá trình hậu xử lý, các Detection được chuyển đến thuật toán Detection Matching để liên kết với ID đèn giao thông trên bản đồ trước khi publish Fine ROI.

### Quy trình Preprocessing, Inference và Postprocessing (hậu xử lí)

Fine Detector gọi hàm `doMultiScaleInference()` trong `tensorrt_yolox.cpp` để thực hiện YOLOX Detection trên các Rough ROI.

### 1. Preprocessing

Hàm `multiScalePreprocessGpu()` chuẩn bị dữ liệu trên GPU.

- Resize ROI bằng Bilinear.
- Sử dụng Letterbox để giữ tỷ lệ ảnh.
- Chuyển định dạng NHWC sang NCHW và áp dụng hệ số chuẩn hóa.

### 2. Inference

TensorRT sử dụng `enqueueV3()` để thực thi mô hình YOLOX trên GPU thông qua CUDA Stream.

### 3. Postprocessing

- Giải mã Bounding Box và thực hiện NMS nếu mô hình chưa tích hợp.
- Lọc các Detection có Confidence thấp.
- Chuyển tọa độ Bounding Box về ảnh gốc (do ảnh có resize để đưa vào YOLO)
- Lưu kết quả để thực hiện ***Detection Matching***.

Các yếu tố ảnh hưởng đến hiệu năng gồm kích thước đầu vào, Batch Size, thời gian truyền dữ liệu CPU–GPU và thời gian Inference.

### Detection Matching

Detection Matching thực hiện liên kết Bounding Box do YOLOX phát hiện với ID đèn giao thông trên bản đồ.

Các hàm chính:

| Hàm | Chức năng |
|---|---|
| `detectionMatch()` | Tính độ dịch chuyển và lựa chọn phương án tốt nhất |
| `calWeightedIou()` | Tính điểm dựa trên IoU và Confidence |
| `evalMatchScore()` | Đánh giá tổng điểm của từng phương án |

**Nguyên lý hoạt động**
1. Tính độ lệch tâm `(dx, dy)` giữa mỗi Expected ROI và từng Detection trong Rough ROI cùng ID. Mỗi độ lệch tạo thành một giả thuyết dịch chuyển.
2. Với mỗi giả thuyết, dịch chuyển bản sao của toàn bộ Expected ROI theo cùng một vector `(dx, dy)`.
3. Tính Weighted IoU giữa từng Expected ROI đã dịch chuyển và các Detection tương ứng với ID đó.
4. Chọn Detection có Weighted IoU cao nhất cho từng ID trong giả thuyết hiện tại.
5. Cộng điểm của các ID để tính tổng Match Score cho từng giả thuyết và lựa chọn giả thuyết có tổng điểm cao nhất.
6. Tạo Fine ROI bằng tọa độ và kích thước Bounding Box được chọn, đồng thời giữ nguyên ID và loại đèn từ bản đồ.

**Công thức:**

***Weighted IoU = Confidence × IoU***

**Match Score = Tổng Weighted IoU lớn nhất của từng ID**

Việc đánh giá toàn bộ tập ROI giúp tận dụng quan hệ không gian giữa các đèn và hạn chế liên kết sai ID.

Các ID không được ghép với Detection sẽ được trả về với ROI có kích thước bằng 0.
# Phần 6 - Traffic Light Classifier

Traffic Light Classifier có nhiệm vụ nhận diện trạng thái đèn giao thông dựa trên Camera Image và Fine ROI do Fine Detector cung cấp.Chức năng: 

- Đồng bộ Image và Fine ROI.
- Lọc ROI theo loại đèn Car hoặc Pedestrian.
- Cắt vùng ảnh tương ứng với từng ROI.
- Kiểm tra kích thước ROI và điều kiện ánh sáng.
- Phân loại màu sắc, hình dạng và trạng thái tín hiệu.
- Publish kết quả TrafficLightArray.

## Các phương pháp phân loại

| Phương pháp | Chức năng |
|---|---|
| HSV Filter | Phân loại dựa trên đặc trưng màu sắc |
| CNN Classifier | Phân loại bằng mô hình Deep Learning |
| Lamp Recognizer | Nhận diện tín hiệu đèn bằng mô hình học máy |

Car Classifier và Pedestrian Classifier sử dụng chung mã nguồn nhưng được khởi tạo với cấu hình tương ứng cho từng loại đèn.

Các ROI có kích thước bằng 0 hoặc độ sáng vượt ngưỡng cho phép được xử lý thành trạng thái UNKNOWN.

Kết quả đầu ra chứa ID đèn, loại đèn, màu sắc, hình dạng, trạng thái và độ tin cậy.
##  Input và Output

Car Classifier và Pedestrian Classifier nhận chung Camera Image và Fine ROI Array, sau đó lọc ROI theo loại đèn được cấu hình.

### 1. Input và Output

| Topic | Message | Chức năng |
|---|---|---|
| `~/input/image` | Image | Ảnh camera |
| `~/input/rois` | TrafficLightRoiArray | Vị trí và ID đèn |
| `~/output/traffic_signals` | TrafficLightArray | Kết quả phân loại |
| `~/output/debug/image` | Image | Hình ảnh debug |

### 2. Cấu trúc Traffic Signal Message

- **TrafficLightArray:** Chứa Header và danh sách các cụm đèn.
- **TrafficLight:** Chứa ID, loại đèn và danh sách các tín hiệu.
- **TrafficLightElement:** Chứa thông tin từng tín hiệu.

| Trường | Ý nghĩa |
|---|---|
| color | Màu sắc đèn |
| shape | Hình dạng tín hiệu |
| status | Trạng thái hoạt động |
| confidence | Độ tin cậy |

Một cụm đèn có thể chứa nhiều TrafficLightElement để biểu diễn đồng thời nhiều tín hiệu.

### 3. Topic đầu ra

- Car Classifier: `classification/car/traffic_signals`
- Pedestrian Classifier: `classification/pedestrian/traffic_signals`

Kết quả phân loại giữ lại ID và loại đèn từ Fine ROI để liên kết với thông tin bản đồ.

## Cấu trúc mã nguồn Traffic Light Classifier

Package `autoware_traffic_light_classifier` được chia thành các thành phần giao tiếp ROS 2, xử lý thuật toán, cấu hình và các phương pháp phân loại.

| File | Chức năng |
|---|---|
| `traffic_light_classifier_node.cpp` | Giao tiếp ROS 2 và Callback |
| `traffic_light_classifier.cpp` | Xử lý ROI và điều phối phân loại |
| `traffic_light_classifier_process.cpp` | Tính độ sáng và chuyển đổi nhãn |
| `classifier_params.cpp` | Đọc Parameter và Label |
| `color_classifier.cpp` | Phân loại bằng HSV |
| `cnn_classifier.cpp` | Phân loại bằng CNN |
| `cnn_lamp_recognizer.cpp` | Nhận diện tín hiệu bằng CNN |
| `single_image_debug_inference_node.cpp` | Kiểm thử ảnh đơn |

Việc tách riêng Node và thuật toán giúp dễ dàng kiểm thử, thay đổi phương pháp phân loại và tối ưu từng thành phần độc lập.

## traffic_light_classifier_node.cpp 

### 1. Constructor

- Khởi tạo ROS 2 Node, Publisher và Subscriber.
- Đọc Parameter và lựa chọn thuật toán phân loại.
- Đồng bộ Camera Image và Fine ROI bằng message_filters.
- Khởi tạo đối tượng Classifier thông qua interface chung.

Hai Parameter quan trọng:

| Parameter | Chức năng |
|---|---|
| `traffic_light_type` | Lựa chọn đèn phương tiện hoặc người đi bộ, 0 là car, 1 là perdestrian |
| `classifier_type` | Lựa chọn HSV, CNN hoặc Lamp Recognizer |

### 2. image_roi_callback()

Callback được kích hoạt khi Image và Fine ROI được đồng bộ.

Quá trình xử lý:

1. Kiểm tra đối tượng Classifier.
2. Chuyển ROS Image sang OpenCV RGB8.
3. Lọc ROI theo loại đèn và cắt vùng ảnh.
4. Kiểm tra độ sáng và thực hiện Classification.
5. Gán ID và xử lý các trường hợp UNKNOWN.
6. Publish TrafficLightArray, Diagnostics và ảnh Debug khi cần.

### 3. Dynamic Parameter

Hàm `on_set_parameters_callback()` hỗ trợ cập nhật ngưỡng HSV trong quá trình Node hoạt động mà không cần biên dịch lại.

### 4. Kiến trúc đa hình

Các thuật toán ColorClassifier, CNNClassifier và CnnLampRecognizer sử dụng chung ClassifierInterface, giúp thay đổi phương pháp phân loại mà vẫn giữ nguyên giao diện ROS 2.

## Phân biệt Car Classifier và Pedestrian Classifier

Hai Classifier sử dụng chung package và class `TrafficLightClassifierNode`, được khởi tạo thành hai ROS 2 Component với cấu hình riêng.

| Đặc điểm | Car Classifier | Pedestrian Classifier |
|---|---|---|
| Đối tượng | Đèn phương tiện | Đèn người đi bộ |
| traffic_light_type | 0 | 1 |
| classifier_type | 1 - CNN | 1 - CNN |
| Model | Car MobileNetV2 | Pedestrian MobileNetV2 |
| Label | lamp_labels.txt | lamp_labels_ped.txt |

Cả hai Node nhận chung Camera Image và Fine ROI Array, sau đó lọc ROI theo `traffic_light_type` (1 or 0).

Việc sử dụng model riêng giúp mỗi Classifier học các đặc trưng phù hợp với hình dạng và trạng thái tín hiệu của từng loại đèn.

Kết quả được publish trên hai topic riêng:

- `classification/car/traffic_signals`
- `classification/pedestrian/traffic_signals`

## Phân loại đèn giao thông bằng HSV

File `color_classifier.cpp` thực hiện phân loại màu đèn bằng phương pháp xử lý ảnh truyền thống.

### 1. Quy trình xử lý

1. Tiếp nhận ảnh ROI.
2. Chuyển đổi sang không gian màu HSV.
3. Sử dụng `cv::inRange()` để phân đoạn màu đỏ, vàng và xanh.
4. Nhị phân hóa bằng `cv::threshold()`.
5. Khử nhiễu bằng Erosion và Dilation.
6. Đếm pixel bằng `cv::countNonZero()`.
7. So sánh tỷ lệ màu và tính Confidence.

### 2. Công thức

**Color Ratio = Số pixel màu / Tổng số pixel ROI**

**Confidence = min(1, Số pixel màu được chọn / 400)**

Màu có tỷ lệ lớn nhất được lựa chọn. Nếu không có màu lớn nhất duy nhất, kết quả là UNKNOWN.

### 3. Ưu điểm

- Thuật toán đơn giản, dễ kiểm thử.
- Có thể chạy trên CPU.
- Hỗ trợ điều chỉnh ngưỡng HSV khi Node hoạt động.

### 4. Hạn chế và vấn đề cần kiểm chứng

- Nhạy cảm với điều kiện ánh sáng.
- Erosion có thể làm mất tín hiệu đèn kích thước nhỏ.
- Confidence phụ thuộc vào số lượng pixel tuyệt đối.
- Cần kiểm tra tính nhất quán giữa RGB8 và BGR2HSV.
- Khả năng nhận diện hình dạng tín hiệu phức tạp còn hạn chế.
## Phân loại đèn giao thông bằng CNN Classifier và Lamp Recognizer

### CNN Classifier

File: `src/classifier/cnn_classifier.cpp`

- Sử dụng mô hình CNN để phân loại toàn bộ cụm đèn.
- Thực hiện inference bằng TensorRT.
- Trả về class ID và confidence.
- Hàm `decode_label()` giải mã nhãn tổ hợp thành
  các TrafficLightElement.
- Các bóng trong cùng nhãn sử dụng chung confidence.

### Lamp Recognizer

File: `src/classifier/cnn_lamp_recognizer.cpp`

- Phát hiện từng bóng đèn bên trong Fine ROI.
- Xác định màu sắc, hình dạng và hướng mũi tên.
- Loại bỏ kết quả trùng hình dạng và hướng,
  giữ kết quả có confidence cao nhất.
- Hỗ trợ confidence riêng cho từng bóng.

## So sánh 3 phương pháp phân loại

| Phương pháp | Nguyên lý |
|---|---|
| HSV | Phân đoạn màu theo ngưỡng |
| CNN | Phân loại toàn bộ cụm đèn |
| Lamp Recognizer | Phát hiện từng bóng đèn |
## Xử lý kết quả và Publish Traffic Signal
File:
- `src/traffic_light_classifier.cpp`
- `src/traffic_light_classifier_node.cpp`

### Quá trình xử lý

1. Phân loại các ảnh ROI hợp lệ.
2. Kiểm tra số lượng kết quả inference.
3. Gán lại traffic_light_id và traffic_light_type.
4. Xử lý ROI không phát hiện được.
5. Kiểm tra ảnh quá sáng hoặc quá tối.
6. Kế thừa Header từ Image đầu vào.
7. Publish TrafficLightArray.

ROI có kích thước bằng 0 hoặc độ sáng ngoài
ngưỡng được gán UNKNOWN với confidence = 0.0.

Nếu inference thất bại, node có thể bỏ qua
lần publish tương ứng.

## Output

Message: `tier4_perception_msgs/msg/TrafficLightArray`

Thông tin kết quả:
- traffic_light_id
- traffic_light_type
- color
- shape
- status
- confidence

Topic:
- `classification/car/traffic_signals`
- `classification/pedestrian/traffic_signals`

# Phần 7 - Input/Output và Rosbag 

| Mức độ | Nhóm dữ liệu | Dữ liệu chi tiết | Nguồn lấy và lưu ý |
|---|---|---|---|
| 🔴 Must have | Rosbag | Camera Image hoặc Compressed Image, CameraInfo, `/tf`, `/tf_static` | Các dữ liệu phải đồng bộ thời gian và hệ tọa độ |
| 🔴 Must have | Map | `/map/vector_map` hoặc `lanelet2_map.osm` và `map_projector_info.yaml` | Bản đồ phải tương ứng với môi trường ghi Rosbag |
| 🔴 Bổ sung nếu thiếu | Camera Calibration và Sensor Kit | Intrinsic YAML, Extrinsic YAML, URDF, Xacro | Nếu Rosbag thiếu CameraInfo hoặc TF Static |
| 🟠 Quan trọng cho đánh giá kết quả | Dataset và Ground Truth | Ảnh gốc, Bounding Box, Traffic Light ID, trạng thái đèn thực tế, Timestamp, Annotation | Có thể tự gán nhãn (mất nhiều thời gian). Phải tương ứng với từng ảnh kiểm thử |
| 🟠 Nếu có thì tốt| Dữ liệu trung gian và Output | Route, Rough ROI, Expected ROI, Fine ROI, Car Traffic Signals, Pedestrian Traffic Signals, Debug Image | Có thể có trong Rosbag hoặc tự sinh khi chạy workflow. Hỗ trợ kiểm thử từng module |
| 🔴 Cần xác nhận | Model AI và Label | YOLOX ONNX + `tlr_labels.txt`, Car Classifier ONNX + `lamp_labels.txt`, Pedestrian Classifier ONNX + `lamp_labels_ped.txt` | [Autoware Models](https://huggingface.co/AutowareFoundation) hỏi là lấy trên Autoware luôn phải không? |
| Quan trọng cho tối ưu | Failure Cases và Baseline | Trường hợp nhận diện sai, bỏ sót, nhầm màu, UNKNOWN, Accuracy, Precision, Recall, FPS, Latency | Tự đo để so sánh trước và sau tối ưu |
|Có thể tự chuẩn bị | Source Code và Dependencies | Map-based Detector, Fine Detector, Classifier, Decompressor, Message Packages, `package.xml`, `CMakeLists.txt` | [Autoware GitHub](https://github.com/autowarefoundation), theo phiên bản đã xác nhận |
| Chủ động chuẩn bị | Phiên bản và môi trường | Autoware Branch, Commit, Ubuntu, ROS 2, CUDA, TensorRT, Docker Image | Tự lựa chọn môi trường local tương thích. Xác nhận yêu cầu phiên bản nếu có và đồng bộ với môi trường công ty khi tích hợp |
| Có thể tự chuẩn bị | Cấu hình hệ thống | Parameter YAML, Launch File, Topic Remapping, QoS, Model Path, Threshold, Precision | Sử dụng cấu hình mặc định của Autoware, điều chỉnh theo Rosbag và lưu lại cấu hình làm baseline trước khi tối ưu |
| Có thể tự sinh | Runtime Data | TensorRT Engine, `/clock`, ROI trung gian, Traffic Signals, Processing Time, GPU Usage, VRAM | Tự tạo khi build, replay và chạy module trên local |
| Chỉ cần nếu thiếu TF động và phải chạy Localization | Localization Data | GNSS, IMU, LiDAR, Vehicle Velocity, `pointcloud_map.pcd` | Xin Mentor tùy phương pháp định vị. Có thể bỏ qua nếu đã có đầy đủ TF cần thiết |