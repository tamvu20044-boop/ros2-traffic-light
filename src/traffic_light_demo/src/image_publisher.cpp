#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <std_msgs/msg/header.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <opencv2/opencv.hpp>

using namespace std::chrono_literals;
class ImagePublisher : public rclcpp::Node
{
    public:
    ImagePublisher():Node("image_publisher")
    {
        publisher_=this->create_publisher<sensor_msgs::msg::Image>("camera/image_raw",10);
        auto callback=std::bind(&ImagePublisher::timer_callback,this);
        timer_=this->create_wall_timer(1s,callback);
        RCLCPP_INFO(this->get_logger(),"Image Publisher started");

    }
    private:
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    std::string image_path_="/home/nguyentamvu/Automotive/traffic_light_ws/src/traffic_light_demo/images/";
    std::vector<std::string> images_ = {"red.png", "yellow.png", "green.png", "unknown.png"};
    size_t index_ = 0;
    void timer_callback()
    {
        std::string filename = image_path_ + images_[index_];
        cv::Mat frame = cv::imread(filename);
        if (frame.empty())
        {   
            RCLCPP_ERROR(this->get_logger(),"Cannot read image: %s",filename.c_str());
            index_ = (index_ + 1) % images_.size();
            return;
        }
        std_msgs::msg::Header header;
        header.stamp = this->now();
        header.frame_id = "camera_optical_frame";
        auto msg = cv_bridge::CvImage(header, "bgr8", frame).toImageMsg();
        publisher_->publish(*msg);
        RCLCPP_INFO(this->get_logger(),"Published: %s | %dx%d",images_[index_].c_str(),frame.cols,frame.rows);
        index_ = (index_ + 1) % images_.size();
    }
};
int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ImagePublisher>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}