#pragma once

#include <filesystem>
#include <string>

namespace CuoGaoFeng {

// 写完整个临时文件并成功替换后，调用方才更新内存中的记录。
bool saveCsv(const std::string& path, const std::string& contents, std::string& error);

} // namespace CuoGaoFeng
