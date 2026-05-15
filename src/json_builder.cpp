#include "json_builder.hpp"

#include <sstream>

namespace {

std::string escapeJson(const std::string& value) {
    std::ostringstream out;
    for (char ch : value) {
        switch (ch) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (static_cast<unsigned char>(ch) < 0x20) {
                out << "\\u"
                    << std::hex << std::uppercase
                    << static_cast<int>(static_cast<unsigned char>(ch))
                    << std::dec << std::nouppercase;
            } else {
                out << ch;
            }
        }
    }
    return out.str();
}

void appendArray(std::ostringstream& out, const char* key, const std::vector<std::string>& items) {
    out << '"' << key << "\": [";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << '"' << escapeJson(items[i]) << '"';
    }
    out << ']';
}

}  // namespace

std::string buildMediaJson(const MediaCatalog& catalog) {
    std::ostringstream out;
    out << "{ ";
    appendArray(out, "audio", catalog.audio);
    out << ", ";
    appendArray(out, "video", catalog.video);
    out << ", ";
    appendArray(out, "images", catalog.images);
    out << " }";
    return out.str();
}
