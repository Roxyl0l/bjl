#include "CsvFile.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <system_error>

#ifdef _WIN32
#include <windows.h>
#endif

namespace CuoGaoFeng {
namespace fs = std::filesystem;
namespace {

bool writeFile(const fs::path& target, const std::string& contents,
               std::string& error) {
    const auto name = target.u8string();
#ifdef _WIN32
    const auto attrs = GetFileAttributesW(target.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_READONLY)) {
        error = "文件为只读，请取消只读属性后重试。\n" + name;
        return false;
    }
#endif
    auto temp = target;
    temp += ".tmp-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());

    // 临时文件和目标文件在同一目录。先检查写入和关闭结果，避免截断旧数据。
    std::error_code ec;
#ifdef _WIN32
    // 数据路径可能包含中文，使用宽字符版本打开，避免窄字符路径按系统代码页解析失败。
    std::FILE* file = _wfopen(temp.c_str(), L"wb");
    if (!file) {
        error = "无法创建临时文件，请检查数据目录写入权限和磁盘空间。\n" + name;
        return false;
    }
    const bool written =
        std::fwrite(contents.data(), 1, contents.size(), file) == contents.size();
    const bool closed = std::fclose(file) == 0;
    if (!written || !closed) {
        error = "写入未完成，请检查剩余磁盘空间。\n" + name;
    } else {
        if (MoveFileExW(temp.c_str(), target.c_str(),
                        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        const auto code = GetLastError();
        if (code == ERROR_SHARING_VIOLATION || code == ERROR_LOCK_VIOLATION) {
            error = "文件正被占用，请关闭打开该文件的 Excel、WPS 等程序后重试。";
        } else if (code == ERROR_ACCESS_DENIED) {
            error = "无法替换文件，请检查文件占用和目录修改权限。";
        } else {
            error = "无法替换文件，Windows 错误码 " + std::to_string(code);
        }
        error += "\n" + name;
    }
#else
    std::ofstream output(temp);
    if (!output) {
        error = "无法创建临时文件，请检查数据目录写入权限和磁盘空间。\n" + name;
        return false;
    }
    output << contents;
    output.close();
    if (!output) {
        error = "写入未完成，请检查剩余磁盘空间。\n" + name;
    } else {
        fs::rename(temp, target, ec);
        if (!ec) return true;
        error = "无法替换文件，" + ec.message();
        error += "\n" + name;
    }
#endif
    fs::remove(temp, ec);
    return false;
}

} // namespace

bool saveCsv(const std::string& path, const std::string& contents, std::string& error) {
    error.clear();
    std::error_code ec;
    auto target = fs::absolute(path, ec);
    if (ec || path.empty()) {
        error = "无法定位数据文件 " + path;
        return false;
    }
    return writeFile(target, contents, error);
}

} // namespace CuoGaoFeng
