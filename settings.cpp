// settings.cpp - 扁平 JSON 读写(不引第三方依赖)
#include "im_fluent_internal.h"
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#include <direct.h>
#define FLUENT_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define FLUENT_MKDIR(p) mkdir((p), 0755)
#endif

namespace Fluent {

// ------------------------------------------------------------ 表操作 ----

const Settings::Entry* Settings::Find(const char* key) const
{
    for (int i = 0; i < Entries.Size; i++)
        if (strcmp(Entries[i].key, key) == 0)
            return &Entries[i];
    return NULL;
}

Settings::Entry* Settings::FindOrCreate(const char* key)
{
    Entry* e = (Entry*)Find(key);
    if (e)
        return e;
    Entry ne;
    memset(&ne, 0, sizeof(ne));
    ImStrncpy(ne.key, key ? key : "", IM_COUNTOF(ne.key));
    Entries.push_back(ne);
    return &Entries.back();
}

void Settings::Clear() { Entries.clear(); dirty = false; }
bool Settings::Has(const char* key) const { return Find(key) != NULL; }

void Settings::SetBool(const char* key, bool v)     { Entry* e = FindOrCreate(key); e->type = Type_Bool;   e->b = v; dirty = true; }
void Settings::SetInt(const char* key, long long v) { Entry* e = FindOrCreate(key); e->type = Type_Int;    e->i = v; dirty = true; }
void Settings::SetFloat(const char* key, double v)  { Entry* e = FindOrCreate(key); e->type = Type_Float;  e->f = v; dirty = true; }

void Settings::SetString(const char* key, const char* v)
{
    Entry* e = FindOrCreate(key);
    e->type = Type_String;
    ImStrncpy(e->s, v ? v : "", IM_COUNTOF(e->s));
    dirty = true;
}

bool Settings::GetBool(const char* key, bool def) const
{
    const Entry* e = Find(key);
    if (!e) return def;
    switch (e->type)
    {
    case Type_Bool:  return e->b;
    case Type_Int:   return e->i != 0;
    case Type_Float: return e->f != 0.0;
    default:         return def;
    }
}

long long Settings::GetInt(const char* key, long long def) const
{
    const Entry* e = Find(key);
    if (!e) return def;
    switch (e->type)
    {
    case Type_Int:   return e->i;
    case Type_Bool:  return e->b ? 1 : 0;
    case Type_Float: return (long long)e->f;
    default:         return def;
    }
}

double Settings::GetFloat(const char* key, double def) const
{
    const Entry* e = Find(key);
    if (!e) return def;
    switch (e->type)
    {
    case Type_Float: return e->f;
    case Type_Int:   return (double)e->i;
    case Type_Bool:  return e->b ? 1.0 : 0.0;
    default:         return def;
    }
}

const char* Settings::GetString(const char* key, const char* def) const
{
    const Entry* e = Find(key);
    return (e && e->type == Type_String) ? e->s : def;
}

// ------------------------------------------------------------- 解析 ----

static const char* SkipWs(const char* p, const char* end)
{
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
        p++;
    return p;
}

static int Hex4(const char* p)
{
    int v = 0;
    for (int i = 0; i < 4; i++)
    {
        const char c = p[i];
        const int d = (c >= '0' && c <= '9') ? c - '0'
                    : (c >= 'a' && c <= 'f') ? c - 'a' + 10
                    : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
        if (d < 0)
            return -1;
        v = v * 16 + d;
    }
    return v;
}

// 把码点写成 UTF-8; 放不下返回 NULL
static char* AppendUtf8(char* o, char* o_end, unsigned int cp)
{
    if (cp < 0x80)
    {
        if (o >= o_end) return NULL;
        *o++ = (char)cp;
    }
    else if (cp < 0x800)
    {
        if (o + 1 >= o_end) return NULL;
        *o++ = (char)(0xC0 | (cp >> 6));
        *o++ = (char)(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x10000)
    {
        if (o + 2 >= o_end) return NULL;
        *o++ = (char)(0xE0 | (cp >> 12));
        *o++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *o++ = (char)(0x80 | (cp & 0x3F));
    }
    else
    {
        if (o + 3 >= o_end) return NULL;
        *o++ = (char)(0xF0 | (cp >> 18));
        *o++ = (char)(0x80 | ((cp >> 12) & 0x3F));
        *o++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *o++ = (char)(0x80 | (cp & 0x3F));
    }
    return o;
}

// p 指向开头的 '"'; 返回结束引号之后的位置, 出错返回 NULL
static const char* ParseJsonString(const char* p, const char* end, char* out, size_t out_size)
{
    if (p >= end || *p != '"')
        return NULL;
    char* o = out;
    char* const o_end = out + out_size - 1;
    p++;
    while (p < end && *p != '"')
    {
        if ((unsigned char)*p < 0x20)
            return NULL;                       // JSON 不允许裸控制字符
        if (*p != '\\')
        {
            if (o >= o_end) return NULL;
            *o++ = *p++;
            continue;
        }
        p++;
        if (p >= end)
            return NULL;
        char plain = 0;
        bool unicode = false;
        unsigned int cp = 0;
        switch (*p++)
        {
        case '"':  plain = '"';  break;
        case '\\': plain = '\\'; break;
        case '/':  plain = '/';  break;
        case 'b':  plain = '\b'; break;
        case 'f':  plain = '\f'; break;
        case 'n':  plain = '\n'; break;
        case 'r':  plain = '\r'; break;
        case 't':  plain = '\t'; break;
        case 'u':
        {
            if (p + 4 > end) return NULL;
            int v = Hex4(p);
            if (v < 0) return NULL;
            p += 4;
            if (v >= 0xD800 && v <= 0xDBFF)     // 前代理: 必须跟一个合法的后代理
            {
                if (p + 6 > end || p[0] != '\\' || p[1] != 'u') return NULL;
                const int lo = Hex4(p + 2);
                if (lo < 0xDC00 || lo > 0xDFFF) return NULL;
                p += 6;
                v = 0x10000 + ((v - 0xD800) << 10) + (lo - 0xDC00);
            }
            else if (v >= 0xD800 && v <= 0xDFFF)
            {
                return NULL;                   // 落单代理项
            }
            cp = (unsigned int)v;
            unicode = true;
            break;
        }
        default: return NULL;
        }
        if (unicode)
        {
            o = AppendUtf8(o, o_end, cp);
            if (!o) return NULL;
        }
        else
        {
            if (o >= o_end) return NULL;
            *o++ = plain;
        }
    }
    if (p >= end || *p != '"')
        return NULL;
    *o = '\0';
    return p + 1;
}

bool Settings::Parse(const char* json)
{
    if (!json)
        return false;
    const char* end = json + strlen(json);
    const char* p = SkipWs(json, end);
    if (p >= end || *p != '{')
        return false;
    p = SkipWs(p + 1, end);
    if (p < end && *p == '}')
    {
        p = SkipWs(p + 1, end);
        if (p != end)
            return false;
        Entries.clear();
        dirty = false;
        return true;
    }

    ImVector<Entry> parsed;
    char key[sizeof(Entry::key)];
    char str[sizeof(Entry::s)];
    bool ok = true;
    while (ok)
    {
        p = ParseJsonString(p, end, key, IM_COUNTOF(key));
        if (!p) { ok = false; break; }
        p = SkipWs(p, end);
        if (p >= end || *p != ':') { ok = false; break; }
        p = SkipWs(p + 1, end);

        Entry e;
        memset(&e, 0, sizeof(e));
        ImStrncpy(e.key, key, IM_COUNTOF(e.key));
        if (p < end && *p == '"')
        {
            p = ParseJsonString(p, end, str, IM_COUNTOF(str));
            if (!p) { ok = false; break; }
            e.type = Type_String;
            ImStrncpy(e.s, str, IM_COUNTOF(e.s));
        }
        else if (end - p >= 4 && strncmp(p, "true", 4) == 0)  { e.type = Type_Bool; e.b = true;  p += 4; }
        else if (end - p >= 5 && strncmp(p, "false", 5) == 0) { e.type = Type_Bool; e.b = false; p += 5; }
        else if (end - p >= 4 && strncmp(p, "null", 4) == 0)  { ok = false; break; }  // 表里没有"空值"这个类型
        else
        {
            const char* num = p;
            bool is_float = false;
            if (p < end && *p == '-')
                p++;
            if (p >= end || *p < '0' || *p > '9') { ok = false; break; }
            if (*p == '0')
                p++;                                   // JSON 不允许前导 0 (如 01)
            else
                while (p < end && *p >= '0' && *p <= '9')
                    p++;
            if (p < end && *p == '.')
            {
                is_float = true;
                p++;
                if (p >= end || *p < '0' || *p > '9') { ok = false; break; }
                while (p < end && *p >= '0' && *p <= '9')
                    p++;
            }
            if (p < end && (*p == 'e' || *p == 'E'))
            {
                is_float = true;
                p++;
                if (p < end && (*p == '+' || *p == '-'))
                    p++;
                if (p >= end || *p < '0' || *p > '9') { ok = false; break; }
                while (p < end && *p >= '0' && *p <= '9')
                    p++;
            }
            char tmp[48];
            const size_t n = (size_t)(p - num);
            if (n >= IM_COUNTOF(tmp)) { ok = false; break; }
            memcpy(tmp, num, n);
            tmp[n] = '\0';
            if (is_float) { e.type = Type_Float; e.f = strtod(tmp, NULL); }
            else          { e.type = Type_Int;   e.i = (long long)strtoll(tmp, NULL, 10); }
        }
        if (e.type == Type_None) { ok = false; break; }
        bool duplicate = false;
        for (int i = 0; i < parsed.Size; ++i)
            if (strcmp(parsed[i].key, e.key) == 0) { duplicate = true; break; }
        if (duplicate) { ok = false; break; }
        parsed.push_back(e);

        p = SkipWs(p, end);
        if (p < end && *p == ',') { p = SkipWs(p + 1, end); continue; }
        if (p < end && *p == '}') { p++; break; }
        ok = false;
    }
    if (ok)
    {
        p = SkipWs(p, end);
        if (p != end)
            ok = false;                                // 对象后面的尾随内容也算坏输入
    }
    if (!ok)
    {
        parsed.clear();
        return false;
    }
    Entries.swap(parsed);
    dirty = false;
    return true;
}

// ------------------------------------------------------------ 序列化 ----

// 转义成 JSON 字符串字面量的内容(不含首尾引号)
static void EscapeJson(const char* s, char* out, size_t out_size)
{
    char* o = out;
    char* const o_end = out + out_size - 1;
    for (; *s; s++)
    {
        char esc[8];
        const char* w = NULL;
        switch (*s)
        {
        case '"':  w = "\\\""; break;
        case '\\': w = "\\\\"; break;
        case '\n': w = "\\n";  break;
        case '\r': w = "\\r";  break;
        case '\t': w = "\\t";  break;
        default:
            if ((unsigned char)*s < 0x20)
            {
                ImFormatString(esc, IM_COUNTOF(esc), "\\u%04X", (unsigned char)*s);
                w = esc;
            }
            else
            {
                if (o < o_end) *o++ = *s;
                continue;
            }
        }
        for (const char* c = w; *c; c++)
            if (o < o_end)
                *o++ = *c;
    }
    *o = '\0';
}

namespace {
struct JsonOut {
    char*  buf;
    size_t cap;
    size_t off;

    void Put(const char* fmt, ...)
    {
        char tmp[1024];
        va_list a;
        va_start(a, fmt);
        const int n = ImFormatStringV(tmp, IM_COUNTOF(tmp), fmt, a);
        va_end(a);
        if (n <= 0)
            return;
        if (buf && off + 1 < cap)
            memcpy(buf + off, tmp, ImMin((size_t)n, cap - off - 1));
        off += (size_t)n;
    }
};
} // namespace

int Settings::ToJson(char* buf, size_t buf_size) const
{
    JsonOut out;
    out.buf = buf;
    out.cap = buf_size;
    out.off = 0;

    out.Put("{\n");
    for (int i = 0; i < Entries.Size; i++)
    {
        const Entry& e = Entries[i];
        const char* sep = (i + 1 < Entries.Size) ? "," : "";
        // 每个字节最坏转义成 \uXXXX (6 字节)
        char key[sizeof(e.key) * 6 + 1];
        EscapeJson(e.key, key, IM_COUNTOF(key));
        switch (e.type)
        {
        case Type_Bool:   out.Put("  \"%s\": %s%s\n", key, e.b ? "true" : "false", sep); break;
        case Type_Int:    out.Put("  \"%s\": %lld%s\n", key, e.i, sep); break;
        case Type_Float:  out.Put("  \"%s\": %.17g%s\n", key, e.f, sep); break;
        case Type_String:
        {
            char val[sizeof(e.s) * 6 + 1];
            EscapeJson(e.s, val, IM_COUNTOF(val));
            out.Put("  \"%s\": \"%s\"%s\n", key, val, sep);
            break;
        }
        default: break;
        }
    }
    out.Put("}\n");

    if (buf && buf_size)
        buf[ImMin(out.off, buf_size - 1)] = '\0';
    return (int)out.off + 1;   // 含结尾 0 的所需长度
}

// ---------------------------------------------------------------- 文件 ----

bool Settings::EnsureDirectoryForFile(const char* file_path)
{
    if (!file_path || !file_path[0])
        return false;
    char dir[512];
    ImStrncpy(dir, file_path, IM_COUNTOF(dir));

    char* last_sep = NULL;
    for (char* s = dir; *s; s++)
        if (*s == '/' || *s == '\\')
            last_sep = s;
    if (!last_sep || last_sep == dir)
        return true;                       // 无目录部分, 或直接位于根(/ 或 C:/)下
    *last_sep = '\0';

    // 逐级创建; 已存在会失败但无妨, 最终以真正写文件时的错误为准
    for (char* s = dir + 1; *s; s++)
        if (*s == '/' || *s == '\\')
        {
            const char saved = *s;
            *s = '\0';
            FLUENT_MKDIR(dir);
            *s = saved;
        }
    FLUENT_MKDIR(dir);
    return true;
}

bool Settings::Load(const char* path)
{
    if (!path)
        return false;
    size_t size = 0;
    void* data = ImFileLoadToMemory(path, "rb", &size, 1);   // 尾附 1 字节 0
    if (!data)
        return false;
    const bool ok = Parse((const char*)data);
    ImGui::MemFree(data);
    return ok;
}

bool Settings::Save(const char* path) const
{
    if (!path)
        return false;
    const int need = ToJson(NULL, 0);
    ImVector<char> buf;
    buf.resize(need);
    ToJson(buf.Data, (size_t)need);
    EnsureDirectoryForFile(path);

    ImFileHandle f = ImFileOpen(path, "wb");
    if (!f)
        return false;
    const bool ok = (ImFileWrite(buf.Data, 1, (size_t)need - 1, f) == (size_t)(need - 1));
    ImFileClose(f);
    return ok;
}

int Settings::DefaultPath(char* buf, size_t buf_size, const char* app_name, const char* file_name)
{
#ifdef _WIN32
    const char* root = getenv("APPDATA");
    const char sep = '\\';
    const char* sub = "";
#else
    const char* root = getenv("XDG_CONFIG_HOME");
    if (root && root[0])
        return ImFormatString(buf, buf_size, "%s/%s/%s", root, app_name, file_name);
    root = getenv("HOME");
    const char sep = '/';
    const char* sub = ".config/";                        // 回落到 $HOME/.config
#endif
    if (!root || !root[0])
    {
        if (buf && buf_size)
            buf[0] = '\0';
        return 0;
    }
    char path[512];
    ImFormatString(path, IM_COUNTOF(path), "%s%c%s%s%c%s", root, sep, sub, app_name, sep, file_name);
    if (buf && buf_size)
        ImFormatString(buf, buf_size, "%s", path);
    return (int)strlen(path) + 1;
}

} // namespace Fluent
