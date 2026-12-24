// MapDisplay.h
// 地图显示模块：读取地图文本，并在上面叠加路线、拥堵和道路状态，
// 最后用不同颜色输出到控制台。

#pragma once

#include "CampusMap.h"

#include <string>
#include <unordered_map>
#include <vector>


// 负责保存原始地图文本，并把它按不同需求叠加后打印出来。
class MapDisplay {
public:
    // 从 mapPath 读取地图文本文件，成功返回 true，失败写入 error。
    bool load(const std::string& mapPath, std::string& error);

    // 原样打印地图（不加任何路线和颜色）。
    void printFullMap() const;
    // 打印完整地图，并从地图正文第一行开始在右侧附加多行文本块。
    void printFullMapWithSidePanel(
        const std::vector<std::string>& panelLines) const;
    // 打印带多条路线颜色的地图。
    void printRouteMap(const CampusMap& map,
                       const std::vector<std::vector<std::string>>& routes,
                       const std::unordered_map<std::string, int>& levelMap) const;
    // 打印道路拥堵图和道路开关状态的地图。
    void printCongestionMap(
        const CampusMap& map,
        const std::unordered_map<std::string, int>& levelMap) const;
    // 打印管理端道路地图：编号路口用黄色数字，开放道路绿色、关闭道路红色。
    void printRoadManagementMap(const CampusMap& map) const;

private:
    // 叠加结果：lines 是叠加后的每一行文字，
    // roles 与 lines 一一对应，记录每个字节使用的颜色。
    struct OverlayResult {
        std::vector<std::string> lines;
        std::vector<std::vector<unsigned char>> roles;
    };

    std::vector<std::string> mapLines_;

    // 打印若干行文字；roles 不为空时按颜色分段输出。
    void printLines(const std::vector<std::string>& lines,
                    const std::vector<std::vector<unsigned char>>* roles = nullptr,
                    bool showLegend = false,
                    const std::vector<std::string>* panelLines = nullptr,
                    std::size_t panelStart = 0) const;
    // 输出一行带颜色内容，不在末尾换行。
    void writeColoredContent(
        const std::string& line,
        const std::vector<unsigned char>* colors) const;
    // 在地图文本上叠加拥堵标记、路线颜色、方向箭头和起点/终点。
    OverlayResult overlay(
        const CampusMap& map,
        const std::vector<std::vector<std::string>>& routes,
        const std::unordered_map<std::string, int>& levelMap) const;
    // 判断某个字符是否属于可以改写的道路字符。
    static bool paintable(char value);
};
