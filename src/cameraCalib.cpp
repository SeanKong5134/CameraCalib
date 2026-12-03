#include <opencv2/opencv.hpp>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

// =============================================================================
// 可调整参数：改这里即可，不需要命令行参数。
// =============================================================================

// 摄像头：数字索引（"0"、"4"）或 /dev/videoX。

// 请求分辨率；实际以摄像头返回为准。
const int kCaptureFps = 30;

const std::string kCameraSource = "4";
const int kCaptureWidth = 1280;
const int kCaptureHeight = 720;
const std::string kOutputDir = cameraCalib_DIR "/result/defaultCam";

// 标定板：11×8 个内点，方格 20mm。
const cv::Size kBoardSize(11, 8);
const float kSquareSize = 0.02f;

// 预览与采集。
const int kDetectEvery = 3;       // 预览每 3 帧检测一次
const double kPreviewScale = 0.5;
const int kMinViews = 5;          // 至少 5 个视角才允许标定

// 输出目录和文件前缀：cameraCalib_1.yml、cameraCalib_2.yml
const std::string kOutputPrefix = "cameraCalib";

const char *kWindowName = "cameraCalib";

using namespace cv;
using namespace std;

int main()
{
    if (std::getenv("DISPLAY") == nullptr)
    {
        cerr << "没有 DISPLAY：现拍现测需要打开摄像头窗口" << endl;
        return -1;
    }

    vector<Point3f> obj;
    for (int i = 0; i < kBoardSize.height; i++)
    {
        for (int j = 0; j < kBoardSize.width; j++)
        {
            obj.push_back(Point3f(j * kSquareSize, i * kSquareSize, 0));
        }
    }

    VideoCapture cap;
    const bool isIndex = !kCameraSource.empty() &&
                         kCameraSource.find_first_not_of("0123456789") == string::npos;
    if (isIndex)
    {
        cap.open(stoi(kCameraSource), CAP_V4L2);
    }
    else
    {
        cap.open(kCameraSource, CAP_V4L2);
    }
    if (!cap.isOpened())
    {
        cerr << "无法打开摄像头: " << kCameraSource << endl;
        return -1;
    }

    cap.set(CAP_PROP_FOURCC, VideoWriter::fourcc('M', 'J', 'P', 'G'));
    cap.set(CAP_PROP_FRAME_WIDTH, kCaptureWidth);
    cap.set(CAP_PROP_FRAME_HEIGHT, kCaptureHeight);
    cap.set(CAP_PROP_FPS, kCaptureFps);
    cap.set(CAP_PROP_BUFFERSIZE, 1); // 少缓存，降低预览延迟

    vector<vector<Point2f>> imagePoints;
    Size imageSize;
    int frameNo = 0;
    int fileIndex = 1; // 输出文件序号
    vector<Point2f> previewCorners;
    bool previewFound = false;

    cout << "请求分辨率: " << kCaptureWidth << "x" << kCaptureHeight << endl;
    cout << "p=采集一帧(全分辨率)  s=标定  q/ESC=退出" << endl;

    while (true)
    {
        Mat frame;
        cap >> frame;
        if (frame.empty())
        {
            cerr << "读取摄像头失败" << endl;
            break;
        }

        if (imageSize.width == 0)
        {
            imageSize = frame.size();
            cout << "实际图像尺寸: " << imageSize << endl;
        }
        if (frame.size() != imageSize)
        {
            cerr << "图像尺寸变化，跳过" << endl;
            continue;
        }

        // 预览用半分辨率；只做显示检测，不用于标定
        Mat preview;
        resize(frame, preview, Size(), kPreviewScale, kPreviewScale, INTER_AREA);

        if (frameNo++ % kDetectEvery == 0)
        {
            Mat previewGray;
            cvtColor(preview, previewGray, COLOR_BGR2GRAY);
            previewFound = findChessboardCorners(
                previewGray, kBoardSize, previewCorners, CALIB_CB_FAST_CHECK);
        }
        if (previewFound)
        {
            drawChessboardCorners(preview, kBoardSize, previewCorners, previewFound);
        }
        putText(preview,
                "p: capture  s: calibrate  q: quit  views: " + to_string(imagePoints.size()),
                Point(20, 40), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 0), 2);
        imshow(kWindowName, preview);
        int key = waitKey(1);

        if (key == 27 || key == 'q')
        {
            break;
        }
        if (key == 'p')
        {
            // 采集时才在全分辨率上检测/亚像素细化，保证标定精度
            Mat imgGray;
            cvtColor(frame, imgGray, COLOR_BGR2GRAY);
            vector<Point2f> imageCornerPoint;
            bool found = findChessboardCorners(imgGray, kBoardSize, imageCornerPoint);
            if (found)
            {
                cornerSubPix(
                    imgGray,
                    imageCornerPoint,
                    Size(11, 11),
                    Size(-1, -1),
                    TermCriteria(TermCriteria::EPS + TermCriteria::COUNT, 30, 1e-6));
            }
            if (!found)
            {
                cerr << "当前画面没有检测到棋盘" << endl;
                continue;
            }
            imagePoints.push_back(imageCornerPoint);
            cout << "已采集 " << imagePoints.size() << " 个视角（全分辨率）" << endl;
        }
        else if (key == 's')
        {
            if (imagePoints.size() < static_cast<size_t>(kMinViews))
            {
                cerr << "至少需要 " << kMinViews << " 个视角，当前 " << imagePoints.size() << endl;
                continue;
            }

            vector<vector<Point3f>> objectPoints(imagePoints.size(), obj);
            Mat cameraMatrix, distCoeffs;
            vector<Mat> rvecs, tvecs;
            double error = 0.0;
            try
            {
                error = calibrateCamera(
                    objectPoints,
                    imagePoints,
                    imageSize,
                    cameraMatrix,
                    distCoeffs,
                    rvecs,
                    tvecs,
                    0,
                    TermCriteria(TermCriteria::COUNT + TermCriteria::EPS, 30, DBL_EPSILON));
            }
            catch (const cv::Exception& e)
            {
                cerr << "标定失败: " << e.what() << endl;
                continue;
            }

            cout << "error: " << error << endl;
            cout << "cameraMatrix : " << cameraMatrix << endl;
            cout << "distCoeffs : " << distCoeffs << endl;

            std::error_code ec;
            std::filesystem::create_directories(kOutputDir, ec);

            // 找下一个不存在的序号：cameraCalib_1.yml、cameraCalib_2.yml ...
            std::string outputPath;
            do
            {
                outputPath = kOutputDir + "/" + kOutputPrefix + "_" +
                             std::to_string(fileIndex++) + ".yml";
            } while (std::filesystem::exists(outputPath));

            FileStorage fs(outputPath, FileStorage::WRITE);
            if (!fs.isOpened())
            {
                cerr << "无法写入 " << outputPath << endl;
                continue;
            }

            fs << "image_width" << imageSize.width
               << "image_height" << imageSize.height
               << "rms" << error
               << "cameraMatrix" << cameraMatrix
               << "distCoeffs" << distCoeffs;
            fs.release();

            cout << "已保存 " << outputPath << endl;
            imagePoints.clear();
        }
    }
    return 0;
}
