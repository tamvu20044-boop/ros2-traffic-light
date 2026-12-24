cmake_minimum_required(VERSION 3.20)
project(traffic_light_demo)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Tim cac thu vien
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(ament_index_cpp REQUIRED)

# V1 - Traffic Light Publisher
add_executable(traffic_light_publisher
  src/traffic_light_publisher.cpp
)

target_link_libraries(traffic_light_publisher
  rclcpp::rclcpp
  ${std_msgs_TARGETS}
)

# V1 - Traffic Light Subscriber
add_executable(traffic_light_subscriber
  src/traffic_light_subscriber.cpp
)

target_link_libraries(traffic_light_subscriber
  rclcpp::rclcpp
  ${std_msgs_TARGETS}
)

# V2 - Image Publisher
add_executable(image_publisher
  src/image_publisher.cpp
)

target_include_directories(image_publisher PRIVATE
  ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(image_publisher
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  ${std_msgs_TARGETS}
  cv_bridge::cv_bridge
  ament_index_cpp::ament_index_cpp
  ${OpenCV_LIBS}
)

# V2 - Image Subscriber
add_executable(image_subscriber
  src/image_subscriber.cpp
)

target_include_directories(image_subscriber PRIVATE
  ${OpenCV_INCLUDE_DIRS}
)

target_link_libraries(image_subscriber
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  cv_bridge::cv_bridge
  ${OpenCV_LIBS}
)

# V3 - Traffic Light Classifier
add_executable(traffic_light_classifier_node
  src/traffic_light_classifier_node.cpp
  src/traffic_light_classifier.cpp
)

# Khai bao duong dan header
target_include_directories(traffic_light_classifier_node PRIVATE
  include
  ${OpenCV_INCLUDE_DIRS}
)

# Lien ket thu vien
target_link_libraries(traffic_light_classifier_node
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
  ${std_msgs_TARGETS}
  cv_bridge::cv_bridge
  ${OpenCV_LIBS}
)
# Cai dat chuong trinh
install(TARGETS
  traffic_light_publisher
  traffic_light_subscriber
  image_publisher
  image_subscriber
  traffic_light_classifier_node
  DESTINATION lib/${PROJECT_NAME}
)

# Cai dat thu muc anh
install(DIRECTORY images
  DESTINATION share/${PROJECT_NAME}
)

ament_package()