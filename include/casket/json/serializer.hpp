#pragma once

#include <iosfwd>
#include <string>

#include <casket/json/types.hpp>

namespace casket::json
{

struct Array;
struct Object;
class Value;

void serialize(const Value& value, std::ostream& os);
void serialize(const Object& object, std::ostream& os);
void serialize(const Array& array, std::ostream& os);

std::string toJson(const Value& value);
std::string toJson(const Object& object);
std::string toJson(const Array& array);

} // namespace casket::json

#include <casket/json/impl/serializer_impl.hpp>