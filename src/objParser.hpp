#pragma once

#include "obj-parser.hpp"
#include "scene-core.hpp"

#include <istream>
#include <string>
#include <vector>

namespace sceneIO::obj {

using ObjError = ::tdr::obj::ParseError;

void toAsset(const ::tdr::obj::ObjReader& reader, Asset& asset);

std::vector<ObjError> parseObj(Asset& asset, const std::string& path);
std::vector<ObjError> parseObj(Asset& asset, std::istream& in, const ::tdr::obj::ReaderConfig& config = {});

}
