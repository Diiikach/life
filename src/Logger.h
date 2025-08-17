#pragma once

#include <iostream>
#include <fstream>
#include <string>
#include <typeinfo>

class Logger {
private:
    bool mode = false;
    std::ofstream logFile;

public:
    Logger(const std::string& filename = "debug.log") {
        logFile.open(filename, std::ios::app);
        logFile << "START OF SESSION" << std::endl;
    }

    ~Logger() {
        if (logFile.is_open()) {
            logFile << "END OF DEBUGGING" << std::endl;
            logFile.close();
        }
    }
    
    void setMode(const bool mode) {
        this->mode = mode;
    }

    template<typename T>
    Logger& operator<<(const T& value) {
        if (logFile.is_open() && mode) {
            logFile << typeid(value).name() << " | ";
            logFile << value << std::endl;
        }
        return *this;
    }
};

extern Logger debugLog;