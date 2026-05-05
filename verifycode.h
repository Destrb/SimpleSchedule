#pragma once
#ifndef CAPTCHA_RECOGNIZER_H
#define CAPTCHA_RECOGNIZER_H

#include <opencv2/opencv.hpp>
#include <string>

std::string GetCode(cv::Mat& Code);

#endif