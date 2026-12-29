#pragma once

#include "core/board.h"
#include "core/io.h"

#include <QPointF>
#include <QRectF>
#include <QVector>

namespace eda {

struct InstanceLayoutOptions {
    QPointF origin{100, 100};
    double gapMil = 100.0;
    int columns = 0;   // <=0: ceil(sqrt(instanceCount))
    QVector<int> instanceIndices;   // 空：摆放全部实例；非空：只摆放这些下标的实例
};

struct InstanceLayoutResult {
    Status status;
    QVector<QPointF> positions;   // 与 board.instances 顺序一致的新 Instance.pos（未选中的保持原位）
    QVector<QRectF> bounds;       // 应用 positions 后的板级包围盒
};

// 计算实例的新坐标，不直接修改 Board；B 的 PlaceTool 通过命令应用。
// 使用 gridLayout（整组居中）后平移到 origin，并按每个实例的旋转/底面包围盒换算成 Instance.pos。
// instanceIndices 非空时只重排指定下标的实例，其余实例保持原坐标。
// 板框非空时要求被摆放实例的包围盒在 outline 内（空 instanceIndices 即全部）；缺封装或下标非法返回失败。
[[nodiscard]] InstanceLayoutResult layoutInstances(
    const Board& board,
    const FootprintResolver& resolveFootprint,
    const InstanceLayoutOptions& options = {});

} // namespace eda
