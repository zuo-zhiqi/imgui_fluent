// widgets/multi_combo.cpp - 多选下拉框实现
#include "im_fluent_internal.h"
#include <string.h>

namespace Fluent {
using namespace Detail;

bool MultiSelectComboBox(const char* label, const char* const* items, int count,
                         bool* selected, const char* preview)
{
    PreLabel(label);
    if (items == nullptr || selected == nullptr || count <= 0)
        return false;

    char id_buf[256];
    HiddenId(id_buf, IM_COUNTOF(id_buf), "fluent_multicombo", label);

    char summary[256] = {};
    if (preview != nullptr)
    {
        ImFormatString(summary, IM_COUNTOF(summary), "%s", preview);
    }
    else
    {
        int nsel = 0;
        for (int i = 0; i < count; i++)
            if (selected[i])
                nsel++;

        if (nsel == 0)
            ImFormatString(summary, IM_COUNTOF(summary), "未选择");
        else if (nsel == count)
            ImFormatString(summary, IM_COUNTOF(summary), "全部");
        else
        {
            int used = 0;
            for (int i = 0; i < count && used < 3; i++)
            {
                if (!selected[i])
                    continue;
                if (used > 0)
                    strncat(summary, ", ", IM_COUNTOF(summary) - strlen(summary) - 1);
                strncat(summary, items[i], IM_COUNTOF(summary) - strlen(summary) - 1);
                used++;
            }
            if (nsel > used)
                strncat(summary, "…", IM_COUNTOF(summary) - strlen(summary) - 1);
        }
    }

    bool changed = false;
    ImGui::SetNextItemWidth(ImGui::CalcItemWidth());
    if (ImGui::BeginCombo(id_buf, summary, ImGuiComboFlags_HeightLargest))
    {
        if (SubtleButton("全选"))
        {
            for (int i = 0; i < count; i++)
                selected[i] = true;
            changed = true;
        }
        ImGui::SameLine();
        if (SubtleButton("清空"))
        {
            for (int i = 0; i < count; i++)
                selected[i] = false;
            changed = true;
        }
        ImGui::Separator();

        for (int i = 0; i < count; i++)
        {
            ImGui::PushID(i);
            if (CheckBox(items[i], &selected[i]))
                changed = true;
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    return changed;
}

} // namespace Fluent
