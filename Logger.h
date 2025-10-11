#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <iomanip>
#include <chrono>
#include <mutex>

namespace fs = std::filesystem;

class Logger {
public:
    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }

    void createLogFile(const std::string& fileName) {
        std::lock_guard<std::mutex> lock(mtx_);
        
        if (!fs::exists("logs")) {
            fs::create_directory("logs");
        }

        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);

        std::stringstream ss;
        ss << std::put_time(std::localtime(&in_time_t), "%y-%m-%d-%H-%M-%S");
        std::string timestamp = ss.str();

        logDir_ = "logs/" + timestamp;
        fs::create_directory(logDir_);

        logFile_ = logDir_ + "/" + fileName;
        file_.open(logFile_, std::ios::out);
    }

    void log(const std::string& message) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (file_.is_open()) {
            file_ << message << std::endl;
        }
    }

    void createNewFile(const std::string& newFileName) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (!logDir_.empty()) {
            logFile_ = logDir_ + "/" + newFileName;
            file_.close();
            file_.open(logFile_, std::ios::out);
        }
    }

private:
    Logger() = default;
    std::ofstream file_;
    std::string logDir_;
    std::string logFile_;
    std::mutex mtx_;

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
};

void Log(const std::string& str) {
    Logger::getInstance().log(str);
}