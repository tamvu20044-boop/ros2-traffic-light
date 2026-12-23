#include <functional>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
class TrafficLightSubscriber : public rclcpp::Node
{
    public:
    TrafficLightSubscriber() :Node("traffic_light_subscriber")
    {
        subscription_ = this->create_subscription<std_msgs::msg::String>(
            "traffic_light/status",
            10,
            std::bind(&TrafficLightSubscriber::topic_callback,this,std::placeholders::_1));
    }
    private:
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
    void topic_callback(std_msgs::msg::String::ConstSharedPtr msg)
    {
        std::string action;
        if(msg->data=="red") action = "stop";
        else if (msg->data=="green") action = "go";
        else if (msg->data=="yellow") action = "caution";
        else action = "unknown";
        RCLCPP_INFO(this->get_logger(),"Received:%s->%s", msg->data.c_str(),action.c_str());
    }
};
int main(int argc, char *argv[])
{
    rclcpp::init(argc,argv);
    auto node = std::make_shared<TrafficLightSubscriber>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}