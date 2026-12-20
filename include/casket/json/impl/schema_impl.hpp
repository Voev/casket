#pragma once

#include <set>
#include <sstream>
#include <casket/json/schema.hpp>

namespace casket::json
{

inline const Value* Schema::getValueByPath(const Object* root, const std::string& path) const noexcept
{
    if (!root)
        return nullptr;

    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string part;
    while (std::getline(ss, part, '.'))
        parts.push_back(part);

    const Object* current = root;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        auto it = current->fields.find(parts[i]);
        if (it == current->fields.end())
            return nullptr;

        const Value& val = it->second;
        if (i == parts.size() - 1)
            return &val;

        const auto* obj = val.get<Object>();
        if (!obj)
            return nullptr;
        current = obj;
    }

    return nullptr;
}

inline void Schema::setValueByPath(Object* root, const std::string& path, Value value) const
{
    if (!root)
        return;

    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string part;
    while (std::getline(ss, part, '.'))
        parts.push_back(part);

    Object* current = root;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        if (i == parts.size() - 1)
        {
            current->fields[parts[i]] = std::move(value);
            return;
        }

        auto it = current->fields.find(parts[i]);
        if (it == current->fields.end() || !it->second.is<Object>())
        {
            current->fields[parts[i]] = Value{Object{}};
            it = current->fields.find(parts[i]);
        }

        auto* obj = it->second.get<Object>();
        if (!obj)
            return;
        current = obj;
    }
}

inline bool Schema::validate(Value& root, std::vector<std::string>& errors) const
{
    if (!root.is<Object>())
    {
        errors.emplace_back("Root must be an object");
        return false;
    }

    auto* obj = root.get<Object>();
    if (!obj)
    {
        errors.emplace_back("Invalid object");
        return false;
    }

    std::set<std::string> knownPaths;
    for (const auto& spec : specs_)
    {
        std::string path(spec->getPath());
        knownPaths.insert(path);

        size_t pos = 0;
        while ((pos = path.find('.', pos)) != std::string::npos)
        {
            knownPaths.insert(path.substr(0, pos));
            ++pos;
        }
    }

    std::vector<std::string> unknown;
    std::function<void(const Object*, const std::string&)> checkUnknown;

    checkUnknown = [&](const Object* current, const std::string& prefix)
    {
        for (const auto& [key, val] : current->fields)
        {
            std::string fullPath = prefix.empty() ? key : prefix + "." + key;

            if (knownPaths.find(fullPath) == knownPaths.end())
            {
                unknown.push_back(fullPath);
                continue;
            }

            if (const auto* nested = val.get<Object>())
            {
                checkUnknown(nested, fullPath);
            }
        }
    };

    checkUnknown(obj, "");

    std::vector<std::string> missing;

    for (const auto& spec : specs_)
    {
        const Value* value = getValueByPath(obj, std::string(spec->getPath()));

        if (!value && spec->getDefault().has_value())
        {
            Value def = std::move(*spec->getDefault());
            setValueByPath(obj, std::string(spec->getPath()), std::move(def));
        }

        if (spec->isRequired() && !value)
        {
            missing.push_back(std::string(spec->getPath()));
            continue;
        }

        if (value)
        {
            std::string error;
            if (!spec->validate(*value, error))
            {
                errors.push_back(std::move(error));
            }
        }
    }

    if (!missing.empty())
    {
        std::string msg = "Required parameters missing: ";
        for (size_t i = 0; i < missing.size(); ++i)
        {
            msg += missing[i];
            if (i < missing.size() - 1)
            {
                msg += ", ";
            }
        }
        errors.push_back(std::move(msg));
    }

    if (!unknown.empty())
    {
        std::string msg = "Unknown parameters: ";
        for (size_t i = 0; i < unknown.size(); ++i)
        {
            msg += unknown[i];
            if (i < unknown.size() - 1)
            {
                msg += ", ";
            }
        }
        errors.push_back(std::move(msg));
    }

    return errors.empty();
}

inline std::string Schema::generateHelp() const
{
    std::ostringstream ss;
    ss << "Parameters:\n" << std::string(60, '-') << "\n";
    for (const auto& spec : specs_)
    {
        ss << "  " << std::setw(25) << std::left << spec->getPath().data();
        ss << " - " << spec->getDescription().data();
        ss << " (type: " << spec->getTypeName() << ")";
        if (spec->isRequired())
            ss << " [required]";
        if (spec->getDefault().has_value())
        {
            ss << " (default: " << spec->getDefault()->toString() << ")";
        }
        ss << "\n";
    }
    return ss.str();
}

} // namespace casket::json