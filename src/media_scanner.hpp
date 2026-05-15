#pragma once

#include "media_types.hpp"

#include <filesystem>
#include <string>

class MediaScanner {
public:
    explicit MediaScanner(std::filesystem::path root);

    MediaCatalog scan() const;

private:
    std::filesystem::path root_;

    static std::string toLower(std::string value);
    static void appendIfMedia(const std::filesystem::path& path, MediaCatalog& catalog);
};
