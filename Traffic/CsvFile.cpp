#include "CsvFile.h"

#include <fstream>

namespace CuoGaoFeng {

bool saveCsv(const std::string& path, const std::string& contents,
             std::string& error) {
    error.clear();
    std::ofstream output(path.c_str());
    if (!output) {
        error = "无法保存数据文件：" + path;
        return false;
    }
    output << contents;
    output.close();
    if (!output) {
        error = "写入数据文件失败：" + path;
        return false;
    }
    return true;
}

} // namespace CuoGaoFeng
