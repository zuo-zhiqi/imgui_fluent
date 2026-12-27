// settings.h - 设置持久化(标准 JSON 对象文本, 显式路径)
#ifndef IM_FLUENT_SETTINGS_H
#define IM_FLUENT_SETTINGS_H

namespace Fluent {

// 扁平的键 -> 值表, 值是 bool / 整数 / 浮点 / 字符串四种之一。
// 读写的是标准 JSON 文档, 因此外部工具同样能编辑; 但只支持"一个对象、值都是标量"的
// 结构, 遇到嵌套对象或数组、重复键、非法数字(前导 +、01、1e 等)或对象后的尾随内容时
// Parse 直接失败(全有或全无, 不猜语义)。
// 容量上限: 键 63 字节, 字符串值 159 字节。Set 超长会被截断, Parse 超长会整份失败。
//
//   Fluent::Settings s;
//   s.Load(path);
//   bool dark = s.GetBool("theme.dark", true);
//   s.SetBool("theme.dark", !dark);
//   s.Save(path);
class Settings {
public:
    enum ValueType { Type_None = 0, Type_Bool, Type_Int, Type_Float, Type_String };

    IMGUI_API void  Clear();
    IMGUI_API bool  Has(const char* key) const;

    IMGUI_API void  SetBool(const char* key, bool v);
    IMGUI_API void  SetInt(const char* key, long long v);
    IMGUI_API void  SetFloat(const char* key, double v);
    IMGUI_API void  SetString(const char* key, const char* v);

    // 读不到该键时返回 def; 类型不符时尽量安全转换(数字->bool 按 !=0, 其余退回 def)。
    IMGUI_API bool          GetBool(const char* key, bool def = false) const;
    IMGUI_API long long     GetInt(const char* key, long long def = 0) const;
    IMGUI_API double        GetFloat(const char* key, double def = 0.0) const;
    IMGUI_API const char*   GetString(const char* key, const char* def = "") const;

    IMGUI_API bool   Dirty() const { return dirty; }
    IMGUI_API void   MarkClean() { dirty = false; }

    IMGUI_API bool Parse(const char* json);                  // 载入 JSON 文本(替换当前内容)
    IMGUI_API int  ToJson(char* buf, size_t buf_size) const; // 类似 snprintf: 返回需要的字节数(含结尾 0)

    IMGUI_API bool Load(const char* path);                   // 读文件 + Parse; 失败返回 false
    IMGUI_API bool Save(const char* path) const;             // ToJson + 建目录 + 写文件

    // 从文件路径取出目录部分并逐级创建(Save 内部会调)。已经存在的层级会被跳过。
    IMGUI_API static bool EnsureDirectoryForFile(const char* file_path);

    // 常用配置目录下的路径(Win: %APPDATA%\<app_name>\<file_name>,
    // Linux/其他: $XDG_CONFIG_HOME 或 $HOME/.config 下)。只是拼字符串, 不建目录。
    // 返回所需字节数(含结尾 0), 拿不到配置目录时返回 0。
    IMGUI_API static int DefaultPath(char* buf, size_t buf_size, const char* app_name,
                                     const char* file_name = "settings.json");

    struct Entry {
        char       key[64];
        ValueType  type;
        bool       b;
        long long  i;
        double     f;
        char       s[160];
    };

    ImVector<Entry> Entries;
    bool dirty = false;

    IMGUI_API const Entry* Find(const char* key) const;
    IMGUI_API Entry*       FindOrCreate(const char* key);
};

} // namespace Fluent
#endif
