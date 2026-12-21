#pragma once

#include <string>

namespace CuoGaoFeng {

// 把完整内容写入数据文件，写入失败时返回错误信息。
bool saveCsv(const std::string& path, const std::string& contents,
             std::string& error);

} // namespace CuoGaoFeng
