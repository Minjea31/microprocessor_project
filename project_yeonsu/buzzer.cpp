#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>

#define GPIO_PIN "84"
#define SYSFS_GPIO_DIR "/sys/class/gpio"
#define GPIO_EXPORT SYSFS_GPIO_DIR "/export"
#define GPIO_UNEXPORT SYSFS_GPIO_DIR "/unexport"

class GPIO {
public:
    static void ExportGPIO(const std::string& pin_num) {
        std::ofstream export_file(GPIO_EXPORT);
        if (!export_file.is_open()) {
            std::cerr << "Failed to open export" << std::endl;
            return;
        }
        export_file << pin_num;
        export_file.close();
    }

    static void UnexportGPIO(const std::string& pin_num) {
        std::ofstream unexport_file(GPIO_UNEXPORT);
        if (!unexport_file.is_open()) {
            std::cerr << "Failed to open unexport" << std::endl;
            return;
        }
        unexport_file << pin_num;
        unexport_file.close();
    }

    static void SetGPIODirection(const std::string& pin_num, const std::string& direction) {
        std::string path = SYSFS_GPIO_DIR "/gpio" + pin_num + "/direction";
        std::ofstream direction_file(path);
        if (!direction_file.is_open()) {
            std::cerr << "Failed to open direction" << std::endl;
            return;
        }
        direction_file << direction;
        direction_file.close();
    }

    static void WriteGPIOValue(const std::string& pin_num, int value) {
        std::string path = SYSFS_GPIO_DIR "/gpio" + pin_num + "/value";
        std::ofstream value_file(path);
        if (!value_file.is_open()) {
            std::cerr << "Failed to open value" << std::endl;
            return;
        }
        value_file << value;
        value_file.close();
    }
};

int main() {
    // GPIO 핀 초기화
    GPIO::ExportGPIO(GPIO_PIN);
    GPIO::SetGPIODirection(GPIO_PIN, "out");

    // GPIO 핀 제어: 1초 간격으로 HIGH/LOW 값 변경
    for (int i = 0; i < 4; ++i) {
        GPIO::WriteGPIOValue(GPIO_PIN, 1);
        usleep(1000000);  // 1초 대기
        GPIO::WriteGPIOValue(GPIO_PIN, 0);
        usleep(1000000);  // 1초 대기
    }

    // GPIO 핀 해제
    GPIO::UnexportGPIO(GPIO_PIN);

    return 0;
}
