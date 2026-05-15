#include "media_scanner.hpp"

#include <algorithm>
#include <cctype>
#include <system_error>

MediaScanner::MediaScanner(std::filesystem::path root)
    : root_(std::move(root)) {}

std::string MediaScanner::toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

void MediaScanner::appendIfMedia(const std::filesystem::path& path, MediaCatalog& catalog) {
    if (!std::filesystem::is_regular_file(path)) {
        return;
    }

    const std::string ext = toLower(path.extension().string().substr(1));
    if (ext.empty()) {
        return;
    }

    const std::string filename = path.filename().string();

    if (audioExtensions().count(ext)) {
        catalog.audio.push_back(filename);
    } else if (videoExtensions().count(ext)) {
        catalog.video.push_back(filename);
    } else if (imageExtensions().count(ext)) {
        catalog.images.push_back(filename);
    }
}

MediaCatalog MediaScanner::scan() const {
    MediaCatalog catalog;

    if (!std::filesystem::exists(root_) || !std::filesystem::is_directory(root_)) {
        return catalog;
    }

    std::error_code ec;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             root_, std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            ec.clear();
            continue;
        }
        appendIfMedia(entry.path(), catalog);
    }

    auto sortNames = [](std::vector<std::string>& items) {
        std::sort(items.begin(), items.end());
    };
    sortNames(catalog.audio);
    sortNames(catalog.video);
    sortNames(catalog.images);

    return catalog;
}
