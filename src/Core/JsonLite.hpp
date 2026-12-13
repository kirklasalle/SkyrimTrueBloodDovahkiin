#pragma once

#include <charconv>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace TrueBlood::Core
{
    /// Bounded, dependency-free RFC-8259 JSON parser for TrueBloodCore.
    /// Enforces maximum file size (1 MiB) and recursion depth (32) to prevent DoS.
    class JsonValue
    {
    public:
        using Array = std::vector<JsonValue>;
        using Object = std::map<std::string, JsonValue, std::less<>>;
        using Variant = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

        JsonValue() = default;
        explicit JsonValue(std::nullptr_t) : _data(nullptr) {}
        explicit JsonValue(bool a_v) : _data(a_v) {}
        explicit JsonValue(double a_v) : _data(a_v) {}
        explicit JsonValue(std::string a_v) : _data(std::move(a_v)) {}
        explicit JsonValue(Array a_v) : _data(std::move(a_v)) {}
        explicit JsonValue(Object a_v) : _data(std::move(a_v)) {}

        [[nodiscard]] bool IsNull() const noexcept { return std::holds_alternative<std::nullptr_t>(_data); }
        [[nodiscard]] bool IsBool() const noexcept { return std::holds_alternative<bool>(_data); }
        [[nodiscard]] bool IsNumber() const noexcept { return std::holds_alternative<double>(_data); }
        [[nodiscard]] bool IsString() const noexcept { return std::holds_alternative<std::string>(_data); }
        [[nodiscard]] bool IsArray() const noexcept { return std::holds_alternative<Array>(_data); }
        [[nodiscard]] bool IsObject() const noexcept { return std::holds_alternative<Object>(_data); }

        [[nodiscard]] bool AsBool(bool a_fallback = false) const noexcept
        {
            if (const auto* p = std::get_if<bool>(&_data))
            {
                return *p;
            }
            return a_fallback;
        }

        [[nodiscard]] double AsDouble(double a_fallback = 0.0) const noexcept
        {
            if (const auto* p = std::get_if<double>(&_data))
            {
                return *p;
            }
            return a_fallback;
        }

        [[nodiscard]] std::int64_t AsInt(std::int64_t a_fallback = 0) const noexcept
        {
            if (const auto* p = std::get_if<double>(&_data))
            {
                if (!std::isfinite(*p) || *p < -9007199254740992.0 || *p > 9007199254740992.0)
                {
                    return a_fallback;
                }
                return static_cast<std::int64_t>(*p);
            }
            return a_fallback;
        }

        [[nodiscard]] std::string AsString(std::string_view a_fallback = {}) const
        {
            if (const auto* p = std::get_if<std::string>(&_data))
            {
                return *p;
            }
            return std::string{a_fallback};
        }

        [[nodiscard]] const Array* AsArray() const noexcept { return std::get_if<Array>(&_data); }
        [[nodiscard]] const Object* AsObject() const noexcept { return std::get_if<Object>(&_data); }

        [[nodiscard]] const JsonValue* Find(std::string_view a_key) const noexcept
        {
            const auto* obj = AsObject();
            if (!obj)
            {
                return nullptr;
            }
            const auto it = obj->find(a_key);
            return (it != obj->end()) ? &it->second : nullptr;
        }

    private:
        Variant _data{nullptr};
    };

    namespace detail
    {
        class JsonParser
        {
        public:
            static constexpr std::size_t kMaxBytes = 1024u * 1024u;
            static constexpr std::size_t kMaxDepth = 32u;

            explicit JsonParser(std::string_view a_src) noexcept : _src(a_src) {}

            bool Parse(JsonValue& a_out)
            {
                if (_src.empty() || _src.size() > kMaxBytes)
                {
                    return false;
                }
                SkipWs();
                if (!ParseValue(a_out, 0u))
                {
                    return false;
                }
                SkipWs();
                return _pos == _src.size();
            }

        private:
            void SkipWs() noexcept
            {
                while (_pos < _src.size())
                {
                    const char c = _src[_pos];
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                    {
                        ++_pos;
                    }
                    else
                    {
                        break;
                    }
                }
            }

            bool ParseValue(JsonValue& a_out, std::size_t a_depth)
            {
                if (a_depth > kMaxDepth)
                {
                    return false;
                }
                SkipWs();
                if (_pos >= _src.size())
                {
                    return false;
                }
                const char c = _src[_pos];
                if (c == '{')
                {
                    return ParseObject(a_out, a_depth);
                }
                if (c == '[')
                {
                    return ParseArray(a_out, a_depth);
                }
                if (c == '"')
                {
                    std::string s;
                    if (!ParseString(s))
                    {
                        return false;
                    }
                    a_out = JsonValue{std::move(s)};
                    return true;
                }
                if (c == 't' && _src.substr(_pos, 4) == "true")
                {
                    _pos += 4;
                    a_out = JsonValue{true};
                    return true;
                }
                if (c == 'f' && _src.substr(_pos, 5) == "false")
                {
                    _pos += 5;
                    a_out = JsonValue{false};
                    return true;
                }
                if (c == 'n' && _src.substr(_pos, 4) == "null")
                {
                    _pos += 4;
                    a_out = JsonValue{nullptr};
                    return true;
                }
                if (c == '-' || (c >= '0' && c <= '9'))
                {
                    return ParseNumber(a_out);
                }
                return false;
            }

            bool ParseString(std::string& a_out)
            {
                if (_pos >= _src.size() || _src[_pos] != '"')
                {
                    return false;
                }
                ++_pos;
                a_out.clear();
                while (_pos < _src.size())
                {
                    const char c = _src[_pos++];
                    if (c == '"')
                    {
                        return true;
                    }
                    if (static_cast<unsigned char>(c) < 0x20u)
                    {
                        return false;
                    }
                    if (c == '\\')
                    {
                        if (_pos >= _src.size())
                        {
                            return false;
                        }
                        const char esc = _src[_pos++];
                        switch (esc)
                        {
                        case '"':
                        case '\\':
                        case '/':
                            a_out.push_back(esc);
                            break;
                        case 'b':
                            a_out.push_back('\b');
                            break;
                        case 'f':
                            a_out.push_back('\f');
                            break;
                        case 'n':
                            a_out.push_back('\n');
                            break;
                        case 'r':
                            a_out.push_back('\r');
                            break;
                        case 't':
                            a_out.push_back('\t');
                            break;
                        case 'u':
                        {
                            if (_pos + 4 > _src.size())
                            {
                                return false;
                            }
                            std::uint32_t cp = 0;
                            const auto res = std::from_chars(
                                _src.data() + _pos, _src.data() + _pos + 4, cp, 16);
                            if (res.ec != std::errc{} || res.ptr != _src.data() + _pos + 4)
                            {
                                return false;
                            }
                            _pos += 4;
                            if (cp < 0x80u)
                            {
                                a_out.push_back(static_cast<char>(cp));
                            }
                            else if (cp < 0x800u)
                            {
                                a_out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
                                a_out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
                            }
                            else
                            {
                                a_out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
                                a_out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
                                a_out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
                            }
                            break;
                        }
                        default:
                            return false;
                        }
                    }
                    else
                    {
                        a_out.push_back(c);
                    }
                }
                return false;
            }

            bool ParseNumber(JsonValue& a_out) noexcept
            {
                const std::size_t start = _pos;
                if (_src[_pos] == '-')
                {
                    ++_pos;
                }
                if (_pos >= _src.size() || !(_src[_pos] >= '0' && _src[_pos] <= '9'))
                {
                    return false;
                }
                if (_src[_pos] == '0')
                {
                    ++_pos;
                }
                else
                {
                    while (_pos < _src.size() && _src[_pos] >= '0' && _src[_pos] <= '9')
                    {
                        ++_pos;
                    }
                }
                if (_pos < _src.size() && _src[_pos] == '.')
                {
                    ++_pos;
                    if (_pos >= _src.size() || !(_src[_pos] >= '0' && _src[_pos] <= '9'))
                    {
                        return false;
                    }
                    while (_pos < _src.size() && _src[_pos] >= '0' && _src[_pos] <= '9')
                    {
                        ++_pos;
                    }
                }
                if (_pos < _src.size() && (_src[_pos] == 'e' || _src[_pos] == 'E'))
                {
                    ++_pos;
                    if (_pos < _src.size() && (_src[_pos] == '+' || _src[_pos] == '-'))
                    {
                        ++_pos;
                    }
                    if (_pos >= _src.size() || !(_src[_pos] >= '0' && _src[_pos] <= '9'))
                    {
                        return false;
                    }
                    while (_pos < _src.size() && _src[_pos] >= '0' && _src[_pos] <= '9')
                    {
                        ++_pos;
                    }
                }
                double val = 0.0;
                const auto res = std::from_chars(_src.data() + start, _src.data() + _pos, val);
                if (res.ec != std::errc{})
                {
                    return false;
                }
                a_out = JsonValue{val};
                return true;
            }

            bool ParseArray(JsonValue& a_out, std::size_t a_depth)
            {
                ++_pos; // '['
                JsonValue::Array arr;
                SkipWs();
                if (_pos < _src.size() && _src[_pos] == ']')
                {
                    ++_pos;
                    a_out = JsonValue{std::move(arr)};
                    return true;
                }
                while (_pos < _src.size())
                {
                    JsonValue elem;
                    if (!ParseValue(elem, a_depth + 1u))
                    {
                        return false;
                    }
                    arr.push_back(std::move(elem));
                    SkipWs();
                    if (_pos < _src.size() && _src[_pos] == ',')
                    {
                        ++_pos;
                        continue;
                    }
                    if (_pos < _src.size() && _src[_pos] == ']')
                    {
                        ++_pos;
                        a_out = JsonValue{std::move(arr)};
                        return true;
                    }
                    return false;
                }
                return false;
            }

            bool ParseObject(JsonValue& a_out, std::size_t a_depth)
            {
                ++_pos; // '{'
                JsonValue::Object obj;
                SkipWs();
                if (_pos < _src.size() && _src[_pos] == '}')
                {
                    ++_pos;
                    a_out = JsonValue{std::move(obj)};
                    return true;
                }
                while (_pos < _src.size())
                {
                    SkipWs();
                    std::string key;
                    if (!ParseString(key))
                    {
                        return false;
                    }
                    SkipWs();
                    if (_pos >= _src.size() || _src[_pos] != ':')
                    {
                        return false;
                    }
                    ++_pos;
                    JsonValue val;
                    if (!ParseValue(val, a_depth + 1u))
                    {
                        return false;
                    }
                    obj.insert_or_assign(std::move(key), std::move(val));
                    SkipWs();
                    if (_pos < _src.size() && _src[_pos] == ',')
                    {
                        ++_pos;
                        continue;
                    }
                    if (_pos < _src.size() && _src[_pos] == '}')
                    {
                        ++_pos;
                        a_out = JsonValue{std::move(obj)};
                        return true;
                    }
                    return false;
                }
                return false;
            }

            std::string_view _src;
            std::size_t _pos{0};
        };
    } // namespace detail

    [[nodiscard]] inline bool ParseJsonString(std::string_view a_src, JsonValue& a_out) noexcept
    {
        try
        {
            detail::JsonParser parser(a_src);
            return parser.Parse(a_out);
        }
        catch (...)
        {
            return false;
        }
    }

    [[nodiscard]] inline bool LoadJsonFile(const std::filesystem::path& a_path, JsonValue& a_out) noexcept
    {
        try
        {
            std::error_code ec;
            const auto sz = std::filesystem::file_size(a_path, ec);
            if (ec || sz == 0u || sz > detail::JsonParser::kMaxBytes)
            {
                return false;
            }
            std::ifstream file(a_path, std::ios::binary);
            if (!file.is_open())
            {
                return false;
            }
            std::ostringstream ss;
            ss << file.rdbuf();
            return ParseJsonString(ss.str(), a_out);
        }
        catch (...)
        {
            return false;
        }
    }
} // namespace TrueBlood::Core
