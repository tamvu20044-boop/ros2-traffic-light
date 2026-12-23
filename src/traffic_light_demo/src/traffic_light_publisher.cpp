#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <array>
#include <cstddef>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

using namespace std::chrono_literals;
class TrafficLightPublisher : public rclcpp::Node 
{
    public:
    TrafficLightPublisher() :Node("traffic_light_publisher")
        {
            publisher_ = this->create_publisher<std_msgs::msg::String>("/traffic_light/status",10);

            auto callback = std::bind(&TrafficLightPublisher::timer_callback,this);
            timer_ = this->create_wall_timer(1s,callback);
        }
    private:
        rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
        rclcpp::TimerBase::SharedPtr timer_;
        std::array<std::string,3> status_={"red","green","yellow"};
        std::size_t index_ = 0;
        void timer_callback()
        {
            std_msgs::msg::String msg;
            msg.data=status_[index_];
            publisher_->publish(msg);
            RCLCPP_INFO(this->get_logger(),"Publishing:%s", msg.data.c_str());
            index_=(index_+1)%status_.size();
        }
};
int main(int argc, char * argv[])
{
    rclcpp::init(argc,argv);
    auto node = std::make_shared<TrafficLightPublisher>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
