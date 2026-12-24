#ifndef TRAFFIC_LIGHT_CLASSIFIER_HPP
#define TRAFFIC_LIGHT_CLASSIFIER_HPP
#include <string>
#include <opencv2/opencv.hpp>
class TrafficLightClassifier
{
    public:
    std::string classify(const cv::Mat& frame);
    private:
    cv::Rect roi_{270, 40, 100, 300};
    int min_pixels_ = 500;
};
#endif