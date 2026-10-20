// widgets/table.cpp - DataGrid 风格表格实现
#include "im_fluent_internal.h"

namespace Fluent {
using namespace Detail;

bool BeginTable(const char* str_id, int columns, ImGuiTableFlags flags, const ImVec2& outer_size, float inner_width)
{
    // WinUI DataGrid: 单元格留白宽松, 行间细分隔线
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(Sc(12.0f), Sc(6.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, Sc(6.0f)));
    if ((flags & (ImGuiTableFlags_Borders | ImGuiTableFlags_NoHostExtendX)) == 0)
        flags |= ImGuiTableFlags_RowBg;
    const bool open = ImGui::BeginTable(str_id, columns, flags, outer_size, inner_width);
    if (!open)
        ImGui::PopStyleVar(2); // ImGui 约定: 返回 false 时不得调用 EndTable
    return open;
}

void EndTable()
{
    ImGui::EndTable();
    ImGui::PopStyleVar(2);
}

} // namespace Fluent
