#include <functional>
#include <memory>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <opencv2/opencv.hpp>
class ImageSubscriber : public rclcpp::Node
{
    public:
    ImageSubscriber() : Node("image_subscriber")
    {
        subscription_=this->create_subscription<sensor_msgs::msg::Image>(
            "/camera/image_raw",
            10,
            std::bind(&ImageSubscriber::image_callback,this,std::placeholders::_1));
        RCLCPP_INFO(this->get_logger(),"Image Subscriber started");
    }
    private:
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
    void image_callback(sensor_msgs::msg::Image::ConstSharedPtr msg)
    {
        try
        {
            cv::Mat frame=cv_bridge::toCvCopy(msg,"bgr8")->image;
            if(frame.empty()) return;
            RCLCPP_INFO(this->get_logger(),"Received:%dx%d Channels:%d",frame.cols,frame.rows,frame.channels());
            cv::imshow("Camera Image", frame);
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
    auto node = std::make_shared<ImageSubscriber>();
    rclcpp::spin(node);
    cv::destroyAllWindows();
    rclcpp::shutdown();
    return 0;
}