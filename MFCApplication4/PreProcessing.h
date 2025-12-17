#pragma once
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

// Gaussian Blur
Mat GaussianFilter(const Mat& src, int ksize = 3, double sigma = 0.5) {
	Mat tmp;
	GaussianBlur(src, tmp, Size(ksize, ksize), sigma);
	return tmp;
}

// Contrast Stretching
Mat ContrastStretching(const Mat& src) {
	double minVal, maxVal;
	minMaxLoc(src, &minVal, &maxVal);

	Mat dst = src.clone();
	for (int i = 0; i < src.rows; i++) {
		for (int j = 0; j < src.cols; j++) {
			dst.at<uchar>(i, j) = (uchar)((src.at<uchar>(i, j) - minVal) * 255.0 / (maxVal - minVal));
		}
	}
	return dst;
}

// 전처리 파이프라인
Mat PreprocessForCNN(const Mat& src) {
	Mat blur = GaussianFilter(src);                 // 노이즈 제거
	Mat contrast = ContrastStretching(blur);        // 명암 대비 조정

	return contrast;
}