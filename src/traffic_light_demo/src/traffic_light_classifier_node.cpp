#include <functional>
#include <memory>
#include <string>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <std_msgs/msg/string.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <opencv2/opencv.hpp>
#include "traffic_light_demo/traffic_light_classifier.hpp"

class TrafficLightClassifierNode : public rclcpp::Node
{
    public:
    TrafficLightClassifierNode(): Node("traffic_light_classifier")
    {
        subscription_ = this->create_subscription<sensor_msgs::msg::Image>(
            "/camera/image_raw",
            10,
            std::bind(&TrafficLightClassifierNode::image_callback,
            this,
            std::placeholders::_1)
        );
        publisher_ = this->create_publisher<std_msgs::msg::String>(
            "traffic_light/status",
            10
        );
        RCLCPP_INFO(this->get_logger(),"Traffic Light Classifer started");
    }
    private:
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
    TrafficLightClassifier classifier_;
    void image_callback(sensor_msgs::msg::Image::ConstSharedPtr msg)
    {
        try
        {
            cv::Mat frame =cv_bridge::toCvCopy(msg, "bgr8")->image;
            std::string result = classifier_.classify(frame);

            std_msgs::msg::String status_msg;
            status_msg.data = result;
            publisher_ ->publish(status_msg);
            RCLCPP_INFO(this->get_logger(), "Detected: %s", result.c_str());
            if (frame.empty()) return;
            cv::rectangle(frame, cv::Rect(270,40,100,300), cv::Scalar(255,0,0),2);
            cv::putText(frame, result, cv::Point(270,30), cv::FONT_HERSHEY_SIMPLEX,0.8,cv::Scalar(255,255,255),2); 
            cv::imshow("Traffic Light Recognition",frame);  
            cv::waitKey(1);
        }
        catch(const cv_bridge::Exception& e)
        { 
            RCLCPP_ERROR(this->get_logger(),"%s",e.what());
        }
    }
};
int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TrafficLightClassifierNode>();
    rclcpp::spin(node);
    cv::destroyAllWindows();
    rclcpp::shutdown();
    return 0;
}