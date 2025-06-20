#include <opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>
#include <chrono>
#include <fcntl.h>
#include <termios.h>

#define GPIO_PIN "84"
#define SYSFS_GPIO_DIR "/sys/class/gpio"
#define GPIO_EXPORT SYSFS_GPIO_DIR "/export"
#define GPIO_UNEXPORT SYSFS_GPIO_DIR "/unexport"

using namespace cv;
using namespace std;

class GPIO {
public:
    static void ExportGPIO(const std::string& pin_num) {
        std::ofstream export_file(GPIO_EXPORT);
        if (!export_file.is_open()) return;
        export_file << pin_num;
        export_file.close();
    }

    static void UnexportGPIO(const std::string& pin_num) {
        std::ofstream unexport_file(GPIO_UNEXPORT);
        if (!unexport_file.is_open()) return;
        unexport_file << pin_num;
        unexport_file.close();
    }

    static void SetGPIODirection(const std::string& pin_num, const std::string& direction) {
        std::string path = SYSFS_GPIO_DIR "/gpio" + pin_num + "/direction";
        std::ofstream direction_file(path);
        if (!direction_file.is_open()) return;
        direction_file << direction;
        direction_file.close();
    }

    static void WriteGPIOValue(const std::string& pin_num, int value) {
        std::string path = SYSFS_GPIO_DIR "/gpio" + pin_num + "/value";
        std::ofstream value_file(path);
        if (!value_file.is_open()) return;
        value_file << value;
        value_file.close();
    }
};

// UART 초기화 함수
int initUART(const char* device) {
    int fd = open(device, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1) {
        perror("UART open failed");
        return -1;
    }

    struct termios options;
    tcgetattr(fd, &options);
    options.c_cflag = B9600 | CS8 | CLOCAL | CREAD;
    options.c_iflag = IGNPAR;
    options.c_oflag = 0;
    options.c_lflag = 0;
    tcflush(fd, TCIFLUSH);
    tcsetattr(fd, TCSANOW, &options);

    return fd;
}

int main() {
    GPIO::ExportGPIO(GPIO_PIN);
    GPIO::SetGPIODirection(GPIO_PIN, "out");

    int uart_fd = initUART("/dev/ttyAMA2");
    if (uart_fd == -1) return -1;

    VideoCapture capture(1, cv::CAP_V4L2);
    if (!capture.isOpened()) {
        cerr << "Error opening video capture" << endl;
        return -1;
    }
    capture.set(CAP_PROP_FRAME_WIDTH, 640);
    capture.set(CAP_PROP_FRAME_HEIGHT, 480);

    CascadeClassifier face_cascade, eye_cascade;
    String face_cascade_name = "/usr/share/opencv4/haarcascades/haarcascade_frontalface_default.xml";
    String eye_cascade_name = "/usr/share/opencv4/haarcascades/haarcascade_eye.xml";
    if (!face_cascade.load(face_cascade_name) || !eye_cascade.load(eye_cascade_name)) {
        cerr << "Error loading cascades" << endl;
        return -1;
    }

    Mat frame, gray;
    auto startTime = chrono::steady_clock::now();
    bool buzzerTriggered = false;

    while (true) {
        capture >> frame;
        if (frame.empty()) break;
        cvtColor(frame, gray, COLOR_BGR2GRAY);

        vector<Rect> faces, eyes;
        face_cascade.detectMultiScale(gray, faces, 1.5, 3, 0, Size(20, 20));
        eye_cascade.detectMultiScale(gray, eyes, 1.5, 3, 0, Size(10, 10));

        for (const auto& f : faces)
            rectangle(frame, f, Scalar(255, 255, 255), 2);
        for (const auto& e : eyes)
            rectangle(frame, e, Scalar(0, 0, 255), 2);

        char signal = '\0';
        if (!faces.empty()) {
            if (!eyes.empty()) {
                signal = '0';
                startTime = chrono::steady_clock::now();
                buzzerTriggered = false;
            } else {
                signal = '0';
                auto currentTime = chrono::steady_clock::now();
                chrono::duration<double> elapsed = currentTime - startTime;

                if (elapsed.count() >= 5.0 && !buzzerTriggered) {
                    for (int i = 0; i < 4; ++i) {
                        GPIO::WriteGPIOValue(GPIO_PIN, 1);
                        usleep(1000000);
                        GPIO::WriteGPIOValue(GPIO_PIN, 0);
                        usleep(1000000);
                    }
                    buzzerTriggered = true;
                }

                string timeText = "Time: " + to_string((int)elapsed.count()) + "s";
                putText(frame, timeText, Point(10, 50), FONT_HERSHEY_SIMPLEX, 1, Scalar(0, 255, 0), 2);
            }
        } else {
            signal = '1';
            startTime = chrono::steady_clock::now();
            buzzerTriggered = false;
        }

        // 항상 전송
        if (signal != '\0') {
            ssize_t written = write(uart_fd, &signal, 1);
            if (written != 1) {
                perror("⚠️ UART write failed");
            }
            cout << "📤 Sent UART signal: " << signal << endl;
        }

        imshow("original", frame);
        if (waitKey(1) == 'q') break;

        usleep(500000);  // 0.5초 대기
    }

    capture.release();
    close(uart_fd);
    destroyAllWindows();
    GPIO::UnexportGPIO(GPIO_PIN);
    return 0;
}
