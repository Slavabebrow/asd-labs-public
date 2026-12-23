#pragma once

#include "types.hpp"
#include <string>
#include <vector>

std::vector<SearchResult> search_naive(const std::vector<std::string>& signatures,
                                       const std::string& data);
