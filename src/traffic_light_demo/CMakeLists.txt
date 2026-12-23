cmake_minimum_required(VERSION 3.20)
project(traffic_light_demo)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

# Tao chuong trinh thuc thi Publisher
add_executable(traffic_light_publisher
  src/traffic_light_publisher.cpp
)
# Lien ket thu vien cho Publisher
target_link_libraries(traffic_light_publisher
  rclcpp::rclcpp
  ${std_msgs_TARGETS}
) 

# Tao chuong trinh thuc thi Subscriber
add_executable(traffic_light_subscriber
  src/traffic_light_subscriber.cpp
)
# Lien ket thu vien cho Subscriber
target_link_libraries(traffic_light_subscriber
  rclcpp::rclcpp
  ${std_msgs_TARGETS}
)
# Cai dat hai chuong trinh thuc thi
install(TARGETS
  traffic_light_publisher
  traffic_light_subscriber
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
