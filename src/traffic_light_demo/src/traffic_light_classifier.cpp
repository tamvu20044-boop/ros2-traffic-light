#include "traffic_light_demo/traffic_light_classifier.hpp"

std::string TrafficLightClassifier::classify(const cv::Mat& frame)
{
    if (frame.empty())return "unknown";
    if (roi_.x < 0 || roi_.y < 0 || roi_.x + roi_.width > frame.cols || roi_.y + roi_.height > frame.rows)return "unknown";
    cv::Mat roi = frame(roi_);
    
    cv::Mat hsv;
    cv::cvtColor(roi, hsv, cv::COLOR_BGR2HSV);

    cv::Mat red_mask1, red_mask2, red_mask, yellow_mask, green_mask;
    cv::inRange(hsv, cv::Scalar(0,100,100), cv::Scalar(10,255,255), red_mask1);
    cv::inRange(hsv, cv::Scalar(170,100,100), cv::Scalar(179,255,255), red_mask2);
    cv::bitwise_or(red_mask1, red_mask2, red_mask);
    cv::inRange(hsv, cv::Scalar(20,100,100), cv::Scalar(35,255,255), yellow_mask);
    cv::inRange(hsv, cv::Scalar(40,255,255), cv::Scalar(90,255,255), green_mask);

    int red_pixels = cv::countNonZero(red_mask);
    int yellow_pixels = cv::countNonZero(yellow_mask);
    int green_pixels = cv::countNonZero(green_mask);

    if(red_pixels>=min_pixels_ && red_pixels>yellow_pixels && red_pixels>green_pixels) return "red"; 
    if(yellow_pixels >= min_pixels_ && yellow_pixels > red_pixels && yellow_pixels > green_pixels) return "yellow";
    if(green_pixels >= min_pixels_ && green_pixels > red_pixels && green_pixels > yellow_pixels) return "green";
    return "unknown";    
}