# cameraCalib

张正友标定法（棋盘格标定法）标定相机内参和外参。 
1.现拍现测，不需要提前拍好照片 
2.用C++的opencv库实现 
3.可以在main函数前面的参数列表里自行根据实际情况修改相机标定参数，
  包括：棋盘格内点数量，标定分辨率，标定帧率，相机口编号
附：使用轮趣C70工业相机进行标定测试

## 运行

CLion 中选择 target `cameraCalib` 运行，**Program arguments 留空**。  
摄像头、分辨率、标定板等参数全部改 `src/cameraCalib.cpp` 的 `main()` 上方常量。

打开摄像头后：

- `p`：当前画面检测到棋盘时采集一个视角（只存角点，不存图片）；
- `s`：至少 5 个视角后标定；
- `q` / `ESC`：退出。

## 可调常量

### 可以自行根据情况调节$main()$函数前面的const参数，参数信息具体有如下：

| 常量 | 默认值 | 作用 |
|---|---|---|
| `kCameraSource` | `"4"` | 摄像头索引或 `/dev/videoX` |
| `kCaptureWidth` | `1920` | 请求宽度 |
| `kCaptureHeight` | `1080` | 请求高度 |
| `kCaptureFps` | `30` | 请求帧率 |
| `kBoardSize` | `11×8` | 棋盘内点 |
| `kSquareSize` | `0.02f` | 方格边长（米） |
| `kDetectEvery` | `3` | 预览每 3 帧检测一次 |
| `kPreviewScale` | `0.5` | 预览缩放比例 |
| `kMinViews` | `5` | 最少采集视角数 |
| `kOutputPrefix` | `"cameraCalib"` | 输出文件前缀 |
| `kOutputDir` | `result/upCam` | 输出目录 |

采集分辨率以摄像头实际返回为准，程序会打印：

```text
请求分辨率: 1920x1080
实际图像尺寸: 1280x720
```

## 输出

每次按 `s` 标定成功后，自动写一个新序号文件：

```text
result/defaultCam/cameraCalib_1.yml
result/defaultCam/cameraCalib_2.yml
result/defaultCam/cameraCalib_3.yml
...
```
#### 如果要创建新的相机标定文件夹，可以修改const常量里的文件路径名 defaultCam -> forwardCam

程序启动后从 `_1` 开始找第一个不存在的编号，不会覆盖已有文件。  
YAML 字段格式保持不变：

```text
image_width
image_height
rms
cameraMatrix
distCoeffs
```

## 注意

- 需要图形界面（`DISPLAY`）才能打开摄像头窗口；
- 标定时要移动棋盘，覆盖不同位置/角度，至少 5 个视角；
- 标定时只开一个摄像头，两个 USB 摄像头同时打开会抢 USB 带宽；
- 换摄像头或换分辨率时，修改 `kCameraSource`、`kCaptureWidth`、`kCaptureHeight` 后重新标定。
