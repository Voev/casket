#pragma once

#include <cstdio>
#include <locale>
#include <ostream>
#include <sstream>
#include <string>
#include <type_traits>

#include <casket/json/value.hpp>
#include <casket/json/serializer.hpp>

namespace casket::json
{

namespace detail
{

inline void writeEscapedString(const std::string& s, std::ostream& os)
{
    os << '"';
    for (unsigned char c : s)
    {
        switch (c)
        {
            case '"':  os << "\\\""; break;
            case '\\': os << "\\\\"; break;
            case '\b': os << "\\b";  break;
            case '\f': os << "\\f";  break;
            case '\n': os << "\\n";  break;
            case '\r': os << "\\r";  break;
            case '\t': os << "\\t";  break;
            default:
                if (c < 0x20)
                {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    os << buf;
                }
                else
                {
                    os << static_cast<char>(c);
                }
        }
    }
    os << '"';
}

inline void writeArray(const Array& arr, std::ostream& os)
{
    os << '[';
    bool first = true;
    for (const auto& elem : arr)
    {
        if (!first) os << ',';
        first = false;
        serialize(elem, os);
    }
    os << ']';
}

inline void writeObject(const Object& obj, std::ostream& os)
{
    os << '{';
    bool first = true;
    for (const auto& [key, val] : obj.fields)
    {
        if (!first) os << ',';
        first = false;
        writeEscapedString(key, os);
        os << ':';
        serialize(val, os);
    }
    os << '}';
}

} // namespace detail

inline void serialize(const Value& value, std::ostream& os)
{
    nonstd::visit(
        [&](auto&& arg)
        {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                detail::writeEscapedString(arg, os);
            else if constexpr (std::is_same_v<T, Integer>)
                os << arg;
            else if constexpr (std::is_same_v<T, Float>)
            {
                std::ostringstream tmp;
                tmp.imbue(std::locale::classic());
                tmp.precision(17);
                tmp << arg;
                std::string s = tmp.str();
                if (s.find('.') == std::string::npos &&
                    s.find('e') == std::string::npos &&
                    s.find('E') == std::string::npos)
                {
                    s += ".0";
                }
                os << s;
            }
            else if constexpr (std::is_same_v<T, Boolean>)
                os << (arg ? "true" : "false");
            else if constexpr (std::is_same_v<T, Null>)
                os << "null";
            else if constexpr (std::is_same_v<T, Array>)
                detail::writeArray(arg, os);
            else if constexpr (std::is_same_v<T, Object>)
                detail::writeObject(arg, os);
        },
        value.variant());
}

inline void serialize(const Object& object, std::ostream& os)
{
    detail::writeObject(object, os);
}

inline void serialize(const Array& array, std::ostream& os)
{
    detail::writeArray(array, os);
}

inline std::string toJson(const Value& value)
{
    std::ostringstream os;
    serialize(value, os);
    return os.str();
}

inline std::string toJson(const Object& object)
{
    std::ostringstream os;
    serialize(object, os);
    return os.str();
}

inline std::string toJson(const Array& array)
{
    std::ostringstream os;
    serialize(array, os);
    return os.str();
}

} // namespace casket::json