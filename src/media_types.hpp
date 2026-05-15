#pragma once

#include <string>
#include <unordered_set>
#include <vector>

struct MediaCatalog {
    std::vector<std::string> audio;
    std::vector<std::string> video;
    std::vector<std::string> images;
};

inline const std::unordered_set<std::string>& audioExtensions() {
    static const std::unordered_set<std::string> exts = {
        "mp3", "wav", "flac", "ogg", "oga", "aac", "m4a", "wma", "opus", "aiff", "aif"
    };
    return exts;
}

inline const std::unordered_set<std::string>& videoExtensions() {
    static const std::unordered_set<std::string> exts = {
        "mpg", "mpeg", "mp4", "m4v", "avi", "mkv", "mov", "webm", "wmv", "flv", "3gp", "ts"
    };
    return exts;
}

inline const std::unordered_set<std::string>& imageExtensions() {
    static const std::unordered_set<std::string> exts = {
        "jpeg", "jpg", "png", "gif", "bmp", "webp", "tiff", "tif", "svg", "ico", "heic", "heif"
    };
    return exts;
}
