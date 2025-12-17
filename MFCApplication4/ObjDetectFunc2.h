#pragma once

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

using namespace std;
using namespace cv;
using namespace cv::dnn;
namespace fs = std::filesystem;
// 클래스 이름 불러오기
static vector<string> LoadClassNames(const string& path) {
	vector<string> names;
	ifstream ifs(path);
	string line;
	while (getline(ifs, line)) {
		if (!line.empty())
			names.push_back(line);
	}
	return names;
}

// 기내 반입 가능 / 불가 간단 매핑
static bool IsAllowedClass(const string& className) {
	// 위험물 간주
	static const vector<string> dangerous = {
		"knife", "scissors", "gun", "pistol", "rifle", "grenade", "explosive", "aerosol"
	};

	for (const auto& d : dangerous) {
		if (className == d)
			return false;
	}

	// 나머지는 기본적으로 반입 가능 처리 (원하는 규칙으로 수정 가능)
	return true;
}

void ParseYoloOutput(
	const Mat& output,
	const Mat& _input,
	const vector<string>& classNames,
	vector<int>& classIds,
	vector<float>& confidences,
	vector<Rect>& boxes,
	float confThreshold = 0.2f,
	int inputWidth = 640,
	int inputHeight = 640
) {
	// 4) YOLOv8 출력 파싱 (차원 변환)
	// [1, 84, 8400] → [84, 8400] → [8400, 84]
	Mat outputs = output.reshape(1, 84);
	transpose(outputs, outputs);

	float* data = (float*)outputs.data;
	int rows = outputs.rows;       // 8400
	int dimensions = outputs.cols; // 84

	// 스케일(원본 사이즈 복원)
	float xFactor = (float)_input.cols / inputWidth;
	float yFactor = (float)_input.rows / inputHeight;

	// 각 디텍션 박스 파싱
	for (int i = 0; i < rows; ++i) {
		float* classesScores = data + 4;

		Point classIdPoint;
		double maxClassScore;

		// 80개 클래스 중 가장 높은 점수 찾기
		Mat scores(1, classNames.size(), CV_32F, classesScores);
		minMaxLoc(scores, nullptr, &maxClassScore, nullptr, &classIdPoint);

		if (maxClassScore >= confThreshold) {
			float cx = data[0];
			float cy = data[1];
			float w = data[2];
			float h = data[3];

			int left = int((cx - 0.5f * w) * xFactor);
			int top = int((cy - 0.5f * h) * yFactor);
			int width = int(w * xFactor);
			int height = int(h * yFactor);

			classIds.push_back(classIdPoint.x);
			confidences.push_back((float)maxClassScore);
			boxes.push_back(Rect(left, top, width, height));
		}

		data += dimensions;
	}
}


Mat DrawDetections(
	const Mat& input,                    // 원본 이미지
	const vector<int>& indices,          // NMS로 살아남은 인덱스들
	const vector<Rect>& boxes,           // 전체 박스 리스트
	const vector<int>& classIds,         // 전체 클래스 ID 리스트
	const vector<float>& confidences,    // 전체 confidence 리스트
	const vector<string>& classNames     // 클래스 이름 리스트
) {
	//5 NMS 결과를 토대로 박스 + 라벨을 그려주는 함수
	Mat result = input.clone();

	for (int idx : indices) {
		Rect box = boxes[idx];
		int classId = classIds[idx];

		string className = (classId >= 0 && classId < (int)classNames.size())
			? classNames[classId]
			: "unknown";

		bool allowed = IsAllowedClass(className);

		Scalar color = allowed ? Scalar(0, 255, 0) : Scalar(0, 0, 255);
		string label = allowed ? "Allowed : " : "Danger : ";
		label += className + " (" + to_string(confidences[idx]).substr(0, 4) + ")";

		// 박스 그리기
		rectangle(result, box, color, 2);

		// 라벨 박스 + 텍스트 그리기
		int baseLine = 0;
		Size labelSize = getTextSize(label, FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseLine);
		int top = max(box.y, labelSize.height);

		rectangle(result,
			Point(box.x, top - labelSize.height - baseLine),
			Point(box.x + labelSize.width, top),
			color, FILLED);

		putText(result, label, Point(box.x, top - 2),
			FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 0, 0), 1);
	}

	return result;
}

Mat DetectObjects(
	const Mat& original,          // 원본 이미지 (bounding box crop에 사용)
	const Mat& preprocessed,      // YOLO 입력용 전처리 이미지
	const string& imageName       // 현재 처리 중인 이미지 이름
) {
	// YOLO 네트워크 객체 (프로그램 실행 중 1번만 생성)
	static Net net;

	// 클래스 이름 목록 (classes.txt에서 로드)
	static vector<string> classNames;

	// 모델 및 클래스 로드 여부 확인용 플래그
	static bool initialized = false;

	// 최초 1회만 모델과 클래스 이름 로드
	if (!initialized) {
		net = readNetFromONNX("yolov8s.onnx");          // YOLOv8 ONNX 모델 로드
		net.setPreferableBackend(DNN_BACKEND_OPENCV);  // OpenCV DNN 백엔드 사용
		net.setPreferableTarget(DNN_TARGET_CPU);       // CPU 추론 설정

		classNames = LoadClassNames("classes.txt");    // 클래스 이름 파일 로드
		initialized = true;
	}

	// 전처리된 이미지를 YOLO 입력 형태(blob)로 변환
	Mat blob;
	blobFromImage(
		preprocessed,
		blob,
		1.0 / 255.0,           // 픽셀 값 정규화
		Size(640, 640),        // YOLO 입력 크기
		Scalar(),
		true,
		false
	);

	// 네트워크 입력 설정
	net.setInput(blob);

	// YOLO 추론 실행
	Mat output = net.forward();

	// 탐지 결과 저장용 벡터
	vector<int> classIds;       // 각 객체의 클래스 ID
	vector<float> confidences;  // 각 객체의 신뢰도
	vector<Rect> boxes;         // 각 객체의 bounding box

	// YOLO 출력 결과 파싱
	ParseYoloOutput(
		output,
		preprocessed,
		classNames,
		classIds,
		confidences,
		boxes
	);

	// Non-Maximum Suppression을 통해 중복 박스 제거
	vector<int> indices;
	NMSBoxes(
		boxes,
		confidences,
		0.2f,    // confidence threshold
		0.45f,   // NMS threshold
		indices
	);

	// 결과 저장 폴더 생성
	fs::create_directories("allowed");
	fs::create_directories("not_allowed");

	int objCount = 0;   // 이미지 내 객체 인덱스

	// 최종 선택된 객체들에 대해 반복
	for (int idx : indices) {

		// 탐지된 객체의 클래스 ID와 이름
		int classId = classIds[idx];
		string className = classNames[classId];

		// bounding box가 이미지 범위를 벗어나지 않도록 보정
		Rect box = boxes[idx] & Rect(0, 0, original.cols, original.rows);

		// 클래스 이름을 기준으로 기내 반입 가능 여부 판단
		bool allowed = IsAllowedClass(className);

		// 원본 이미지에서 해당 객체 영역만 crop
		Mat cropped = original(box).clone();

		// 판정 결과에 따라 저장할 폴더 결정
		string folder = allowed ? "allowed/" : "not_allowed/";

		// 클래스명 + 이미지명 + 객체 번호로 파일명 생성
		string saveName =
			folder +
			className + "_" +
			imageName + "_" +
			to_string(objCount++) + ".jpg";

		// crop된 객체 이미지 저장
		imwrite(saveName, cropped);

		// 저장된 파일 정보 출력
		cout << "Saved crop: " << saveName << endl;
	}

	CString debugMsg;
	debugMsg.Format(_T("탐지된 객체 수: %d개"), (int)indices.size());
	AfxMessageBox(debugMsg); // 실행 시 몇 개 잡혔는지 창이 뜹니다.

	// 추가된 부분: 박스가 그려진 결과 이미지를 생성하여 리턴
	return DrawDetections(original, indices, boxes, classIds, confidences, classNames);
}


