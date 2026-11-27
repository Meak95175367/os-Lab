#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/statvfs.h>
#include <utility>
#include <vector>

namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return "";
    }
    return value.substr(first, value.find_last_not_of(" \t") - first + 1);
}

std::string readCpuName() {
    std::ifstream cpuInfo("/proc/cpuinfo");
    std::string line;
    while (std::getline(cpuInfo, line)) {
        const auto separator = line.find(':');
        if (separator != std::string::npos) {
            const std::string key = trim(line.substr(0, separator));
            if (key == "model name" || key == "Hardware") {
                return trim(line.substr(separator + 1));
            }
        }
    }
    return "ไม่พบข้อมูล";
}

std::string readOsInfo(const std::string& key) {
    std::ifstream osRelease("/etc/os-release");
    std::string line;
    while (std::getline(osRelease, line)) {
        if (line.rfind(key + "=", 0) == 0) {
            std::string value = line.substr(key.size() + 1);
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }
            return value;
        }
    }
    return "ไม่พบข้อมูล";
}

void printMemoryInfo() {
    std::ifstream memInfo("/proc/meminfo");
    std::string line;
    long long totalKb = 0;
    long long availableKb = 0;

    while (std::getline(memInfo, line)) {
        std::istringstream row(line);
        std::string key;
        long long value = 0;
        row >> key >> value;
        if (key == "MemTotal:") {
            totalKb = value;
        } else if (key == "MemAvailable:") {
            availableKb = value;
        }
    }

    if (totalKb == 0) {
        std::cout << "หน่วยความจำ: ไม่พบข้อมูล\n";
        return;
    }

    const double totalGb = totalKb / (1024.0 * 1024.0);
    const double availableGb = availableKb / (1024.0 * 1024.0);
    std::cout << std::fixed << std::setprecision(2)
              << "หน่วยความจำทั้งหมด: " << totalGb << " GB\n"
              << "หน่วยความจำที่ใช้ได้: " << availableGb << " GB\n";
}

void printStorageInfo() {
    struct statvfs storage {};
    if (statvfs("/", &storage) != 0) {
        std::cout << "พื้นที่จัดเก็บข้อมูล: อ่านข้อมูลไม่ได้\n";
        return;
    }

    const double totalGb =
        static_cast<double>(storage.f_blocks) * storage.f_frsize / (1024.0 * 1024.0 * 1024.0);
    const double availableGb =
        static_cast<double>(storage.f_bavail) * storage.f_frsize / (1024.0 * 1024.0 * 1024.0);
    std::cout << std::fixed << std::setprecision(2)
              << "พื้นที่จัดเก็บข้อมูล (/): " << totalGb << " GB ทั้งหมด, "
              << availableGb << " GB ว่าง\n";
}

void printProcesses() {
    std::vector<std::pair<int, std::string>> processes;
    std::error_code error;

    for (std::filesystem::directory_iterator it("/proc", error), end;
         !error && it != end; it.increment(error)) {
        const std::string filename = it->path().filename().string();
        if (filename.empty() ||
            !std::all_of(filename.begin(), filename.end(),
                         [](unsigned char ch) { return std::isdigit(ch); })) {
            continue;
        }

        const int pid = std::stoi(filename);
        std::ifstream comm(it->path() / "comm");
        std::string name;
        if (comm >> name) {
            processes.emplace_back(pid, name);
        }
    }

    std::sort(processes.begin(), processes.end());
    std::cout << "\nรายการ Process ที่กำลังทำงาน (" << processes.size() << " รายการ):\n";
    std::cout << std::left << std::setw(10) << "PID" << "ชื่อ Process\n";
    for (const auto& [pid, name] : processes) {
        std::cout << std::left << std::setw(10) << pid << name << '\n';
    }
}

}  // namespace

int main() {
    std::cout << "=== ข้อมูลคอมพิวเตอร์ ===\n"
              << "ชื่อ CPU: " << readCpuName() << '\n'
              << "ระบบปฏิบัติการ: " << readOsInfo("PRETTY_NAME") << '\n'
              << "Version: " << readOsInfo("VERSION_ID") << '\n';
    printMemoryInfo();
    printStorageInfo();
    printProcesses();
    return 0;
}
