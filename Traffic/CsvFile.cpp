// 数据文件写入工具的实现：
// saveCsv() 先打开文件，再一次性写入完整文本，最后检查写入是否成功。

#include "CsvFile.h"

#include <fstream>

namespace CuoGaoFeng {

// 把完整内容写入数据文件。
// 参数 path：目标文件路径；contents：要写入的完整文本；error：失败时写入错误原因。
// 返回：true 表示写入成功；false 表示打开文件失败或写入失败。
// 主要步骤：
//   1. 清空错误信息并打开文件；
//   2. 写入全部内容后关闭文件；
//   3. 检查流状态，判断是否写入成功。
bool saveCsv(const std::string& path, const std::string& contents,
             std::string& error) {
    // 先清空上一次的错误信息，避免调用方读到旧内容。
    error.clear();
    // 以文本方式覆盖写入目标文件；如果文件不存在会自动创建。
    std::ofstream output(path.c_str());
    // 打开文件失败，记录原因并返回 false。
    if (!output) {
        error = "无法保存数据文件：" + path;
        return false;
    }
    // 写入完整内容并立即关闭文件，确保数据从缓冲区刷新到文件。
    output << contents;
    output.close();
    // 关闭后检查流状态，判断写入过程中是否出错。
    if (!output) {
        error = "写入数据文件失败：" + path;
        return false;
    }
    return true;
}

} // namespace CuoGaoFeng
