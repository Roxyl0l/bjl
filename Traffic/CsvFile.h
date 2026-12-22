// 数据文件写入工具：
// 提供 saveCsv()，把一段完整文本写入指定文件，供公告等数据保存时复用。

#pragma once

#include <string>

namespace CuoGaoFeng {

// 把完整内容写入数据文件，写入失败时返回错误信息。
// 参数 path：目标文件路径；contents：要写入的完整文本；error：失败时写入错误原因。
// 返回：true 表示写入成功；false 表示打开文件失败或写入失败。
bool saveCsv(const std::string& path, const std::string& contents,
             std::string& error);

} // namespace CuoGaoFeng
