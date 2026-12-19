#pragma once

#include <Geode/Geode.hpp>
#include <unordered_map>

using namespace geode::prelude;

std::unordered_map<int, std::string> const& getLayerNames(EditorUI* editor = EditorUI::get());
std::string getLayerName(int layer, EditorUI* editor = EditorUI::get());
