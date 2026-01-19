#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <filesystem>

// 日志级别
enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class Logger {
private:
    std::ostream* outputStream;
    bool fileOwner;
    LogLevel currentLevel;
    std::string logFilePath;

    // 获取当前时间字符串（用于日志内容）
    std::string getCurrentTime() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;

        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        ss << "." << std::setfill('0') << std::setw(3) << ms.count();
        return ss.str();
    }

    // 生成文件名时间戳（年月日时分）
    std::string getFilenameTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);

        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y%m%d%H%M");
        return ss.str();
    }

    // 创建日志目录
    bool createLogDirectory(const std::string& path) {
        try {
            std::filesystem::create_directories(path);
            return true;
        }
        catch (const std::exception& e) {
            std::cerr << "Failed to create log directory: " << e.what() << std::endl;
            return false;
        }
    }

    // 日志级别转字符串
    std::string levelToString(LogLevel level) {
        switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARN";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKNOWN";
        }
    }

public:
    // 构造函数 - 自动初始化日志文件
    Logger(LogLevel level = LogLevel::INFO)
        : outputStream(&std::cout), fileOwner(false), currentLevel(level) {

        // 自动设置日志文件
        std::string logDir = "./Log/";
        std::string filename = getFilenameTimestamp() + ".log";
        logFilePath = logDir + filename;

        if (createLogDirectory(logDir)) {
            setOutputFile(logFilePath);
        }
        else {
            std::cerr << "Will log to console only, failed to create log directory." << std::endl;
        }
    }

    // 设置输出文件
    void setOutputFile(const std::string& filename) {
        if (fileOwner && outputStream != &std::cout) {
            delete outputStream;
        }

        std::ofstream* file = new std::ofstream(filename, std::ios::app);
        if (file->is_open()) {
            outputStream = file;
            fileOwner = true;
            logFilePath = filename;

            // 记录日志文件开始信息
            log(LogLevel::INFO, "Log file started: " + filename);
        }
        else {
            outputStream = &std::cout;
            fileOwner = false;
            log(LogLevel::ERROR, "Failed to open log file: " + filename);
        }
    }

    // 设置日志级别
    void setLevel(LogLevel level) {
        currentLevel = level;
    }

    // 获取当前日志文件路径
    std::string getLogFilePath() const {
        return logFilePath;
    }

    // 记录日志
    void log(LogLevel level, const std::string& message) {
        if (level < currentLevel) return;

        *outputStream << "[" << getCurrentTime() << "] "
            << "[" << levelToString(level) << "] "
            << message << std::endl;

        // 确保立即刷新到文件（对于重要日志）
        if (level >= LogLevel::WARNING) {
            outputStream->flush();
        }
    }

    // 析构函数
    ~Logger() {
        if (fileOwner && outputStream != &std::cout) {
            log(LogLevel::INFO, "Log file closed: " + logFilePath);
            outputStream->flush();
            delete outputStream;
        }
    }
};

// 全局日志对象 - 构造时自动初始化
static Logger g_logger;

// 日志宏
#define LOG_DEBUG(message) g_logger.log(LogLevel::DEBUG, message)
#define LOG_INFO(message) g_logger.log(LogLevel::INFO, message)
#define LOG_WARN(message) g_logger.log(LogLevel::WARNING, message)
#define LOG_ERROR(message) g_logger.log(LogLevel::ERROR, message)

// 支持流式输出的宏
#define LOG_DEBUG_STREAM(message) do { \
    std::stringstream ss; \
    ss << message; \
    g_logger.log(LogLevel::DEBUG, ss.str()); \
} while(0)

#define LOG_INFO_STREAM(message) do { \
    std::stringstream ss; \
    ss << message; \
    g_logger.log(LogLevel::INFO, ss.str()); \
} while(0)

#define LOG_WARN_STREAM(message) do { \
    std::stringstream ss; \
    ss << message; \
    g_logger.log(LogLevel::WARNING, ss.str()); \
} while(0)

#define LOG_ERROR_STREAM(message) do { \
    std::stringstream ss; \
    ss << message; \
    g_logger.log(LogLevel::ERROR, ss.str()); \
} while(0)