#pragma once
// 编辑决策层：只放纯函数与轻量结构，不依赖窗口/组件，便于离线断言。
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>
#include <juce_core/juce_core.h>

// 四编辑模式：顺序即 F1→F4 / 下拉与按钮下标（Shuffle / Slip / Spot / Grid）。
enum class EditMode { Shuffle = 0, Slip = 1, Spot = 2, Grid = 3 };

namespace edit_policy {

inline constexpr int kSampleRate = 48000;

// —— 模式 / 吸附 / 落点换算 ——
inline int effectiveGrid(bool snapOn, int gridSizeId, bool tempSnap) {
    return (snapOn || tempSnap) ? (gridSizeId == 2 ? 4800 : gridSizeId == 3 ? 48000 : 480) : 1;
}
inline int64_t rawSampleAt(double px, double scale, int64_t minimum = 0) {
    return std::max<int64_t>(minimum, std::llround(px * kSampleRate / scale));
}
inline int64_t snapToGrid(int64_t sample, int64_t grid) {
    if (grid <= 1) return sample;
    return std::llround(double(sample) / double(grid)) * grid;
}
// 抓取落点：先算原始落点（夹到 0），吸附开时再按网格取整；Slip 传 false 得到原始值。
inline int64_t dragTarget(int64_t start, int64_t delta, int64_t grid, bool snapEnabled) {
    const auto raw = std::max<int64_t>(0, start + delta);
    return snapEnabled ? snapToGrid(raw, grid) : raw;
}

// —— Shuffle（拖曳模式，同轨 ripple）——
struct ClipSpan { int64_t start = 0, end = 0; int index = -1; };

// 拖拽：取出被拖片段，其余按原相对顺序紧贴排（首段贴 0）；按落点决定插入位
// （紧贴排布下，中心 < 落点的片段数 k）；被拖片段插在第 k 位，其后片段顺移。返回按输入顺序的新起点。
inline std::optional<std::vector<int64_t>> planShuffleMove(const std::vector<ClipSpan>& spans, int movingIndex, int64_t dropSample, bool locked) {
    if (locked || movingIndex < 0 || movingIndex >= int(spans.size())) return std::nullopt;
    std::vector<int> order;
    for (int i = 0; i < int(spans.size()); ++i) if (i != movingIndex) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return spans[size_t(a)].start < spans[size_t(b)].start; });
    std::vector<ClipSpan> packed; // 其余片段紧贴排布（index 保留原下标）
    int64_t cursor = 0;
    for (int i : order) {
        const int64_t length = std::max<int64_t>(0, spans[size_t(i)].end - spans[size_t(i)].start);
        packed.push_back({cursor, cursor + length, i});
        cursor += length;
    }
    const int64_t movingLength = std::max<int64_t>(0, spans[size_t(movingIndex)].end - spans[size_t(movingIndex)].start);
    size_t k = 0;
    for (const auto& item : packed) {
        if (item.start + (item.end - item.start) / 2 < dropSample) ++k;
        else break;
    }
    std::vector<int64_t> result(spans.size(), 0);
    for (size_t i = 0; i < packed.size(); ++i) result[size_t(packed[i].index)] = i < k ? packed[i].start : packed[i].start + movingLength;
    result[size_t(movingIndex)] = k == 0 ? 0 : packed[k - 1].end;
    return result;
}

// 删除：start ≥ 被删片段 end 的同轨片段整体前移被删长度。返回按输入顺序的新起点（被删下标的值不参与应用）。
inline std::optional<std::vector<int64_t>> planShuffleRemove(const std::vector<ClipSpan>& spans, int removeIndex, bool locked) {
    if (locked || removeIndex < 0 || removeIndex >= int(spans.size())) return std::nullopt;
    const auto removed = spans[size_t(removeIndex)];
    const int64_t removedLength = std::max<int64_t>(0, removed.end - removed.start);
    std::vector<int64_t> result(spans.size());
    for (size_t i = 0; i < spans.size(); ++i) result[i] = spans[i].start >= removed.end ? spans[i].start - removedLength : spans[i].start;
    return result;
}

// —— Spot（定点模式）起点解析：只接受纯十进制数字（非负整数，无空格/符号，超 int64 溢出拒绝）——
inline std::optional<int64_t> parseSpotStart(const juce::String& text) {
    const auto utf8 = text.toStdString();
    if (utf8.empty()) return std::nullopt;
    for (unsigned char ch : utf8) if (ch < '0' || ch > '9') return std::nullopt;
    int64_t value = 0;
    const auto parsed = std::from_chars(utf8.data(), utf8.data() + utf8.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != utf8.data() + utf8.size()) return std::nullopt;
    return value;
}

// —— Smart Tool 区域命中（clipBox = x,y,w,h；h=78 时每段 26 px；下 1/3 距左右边 ≤ edgePx 为修整）——
enum class ToolZone { None, Selector, Grabber, TrimmerLeft, TrimmerRight };
inline ToolZone zoneFor(int x, int y, int w, int h, int px, int py, int edgePx = 8) {
    if (w <= 0 || h <= 0 || px < x || px >= x + w || py < y || py >= y + h) return ToolZone::None;
    const int rel = py - y;
    if (rel < h / 3) return ToolZone::Selector;
    if (rel < (h * 2) / 3) return ToolZone::Grabber;
    const int leftInset = px - x, rightInset = (x + w - 1) - px;
    if (leftInset <= edgePx && leftInset <= rightInset) return ToolZone::TrimmerLeft;
    if (rightInset <= edgePx) return ToolZone::TrimmerRight;
    return ToolZone::Grabber;
}
// 区域对应的既有工具编号：0 选择 / 1 裁剪 / 2 抓取。
inline int zoneTool(ToolZone zone) {
    return zone == ToolZone::Grabber ? 2 : (zone == ToolZone::TrimmerLeft || zone == ToolZone::TrimmerRight) ? 1 : 0;
}

// —— Tab / Shift+Tab 片段边界跳转（bounds 需已排序去重）——
inline std::optional<int64_t> nextBoundary(const std::vector<int64_t>& sortedBounds, int64_t cursor, int direction) {
    if (direction > 0) {
        auto it = std::upper_bound(sortedBounds.begin(), sortedBounds.end(), cursor);
        return it == sortedBounds.end() ? std::nullopt : std::optional<int64_t>(*it);
    }
    if (direction < 0) {
        auto it = std::lower_bound(sortedBounds.begin(), sortedBounds.end(), cursor);
        if (it == sortedBounds.begin()) return std::nullopt;
        --it;
        return *it;
    }
    return std::nullopt;
}

} // namespace edit_policy