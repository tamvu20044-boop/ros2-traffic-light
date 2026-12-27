
## Lộ trình đọc source code 

| Phần | Nội dung | Trạng thái |
|---|---|---|
| 1 | Tổng quan kiến trúc và Launch File | Đã trình bày |
| 2 | Message, Topic và cấu trúc dữ liệu | Tiếp theo |
| 3 | Image Decompressor | Chưa đọc chi tiết |
| 4 | Map-based Detector | Chưa đọc chi tiết |
| 5 | Fine Detector | Chưa đọc chi tiết |
| 6 | Traffic Light Classifier | Chưa đọc chi tiết |
| 7 | CMakeLists, package.xml và dependency | Chưa phân tích đầy đủ |
| 8 | Phương án tách và triển khai local | Chưa thực hiện |
## Phần 1
## Tổng hợp Input và Output

| Node | Input | Output |
|---|---|---|
| Decompressor | Compressed Image | Raw Image |
| Map-based Detector | Map, CameraInfo, TF, Route tùy chọn | Expected ROI, Rough ROI |
| Fine Detector | Raw Image, Expected ROI, Rough ROI | Detected ROI |
| Car Classifier | Raw Image, Detected ROI | Car Traffic Signals |
| Pedestrian Classifier | Raw Image, Detected ROI | Pedestrian Traffic Signals |
## Phần 2 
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