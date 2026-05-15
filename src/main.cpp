#include "http_server.hpp"
#include "json_builder.hpp"
#include "media_scanner.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <thread>

#include <pwd.h>
#include <unistd.h>

namespace {

struct Options {
    std::filesystem::path scanPath;
    std::chrono::seconds interval{60};
    bool httpMode{false};
    uint16_t httpPort{1234};
};

void printUsage(const char* program) {
    std::cerr
        << "Usage: " << program << " [options]\n"
        << "Options:\n"
        << "  -p, --path <dir>       Directory to scan (default: $HOME)\n"
        << "  -i, --interval <sec>   Scan interval in seconds (default: 60)\n"
        << "  -H, --http             Serve JSON over HTTP instead of writing a file\n"
        << "      --port <port>      HTTP port (default: 1234, used with --http)\n"
        << "  -h, --help             Show this help\n";
}

std::filesystem::path defaultHomeDirectory() {
    if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
        return home;
    }

    if (passwd* pw = getpwuid(getuid()); pw != nullptr && pw->pw_dir != nullptr) {
        return pw->pw_dir;
    }

    return std::filesystem::current_path();
}

std::optional<Options> parseArgs(int argc, char* argv[]) {
    Options options;
    options.scanPath = defaultHomeDirectory();

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        auto needValue = [&](const char* flag) -> std::optional<std::string> {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << flag << '\n';
                return std::nullopt;
            }
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return std::nullopt;
        }
        if (arg == "-p" || arg == "--path") {
            const auto value = needValue(arg.c_str());
            if (!value) {
                return std::nullopt;
            }
            options.scanPath = *value;
        } else if (arg == "-i" || arg == "--interval") {
            const auto value = needValue(arg.c_str());
            if (!value) {
                return std::nullopt;
            }
            try {
                const long seconds = std::stol(*value);
                if (seconds <= 0) {
                    throw std::invalid_argument("interval must be positive");
                }
                options.interval = std::chrono::seconds(seconds);
            } catch (const std::exception&) {
                std::cerr << "Invalid interval: " << *value << '\n';
                return std::nullopt;
            }
        } else if (arg == "-H" || arg == "--http") {
            options.httpMode = true;
        } else if (arg == "--port") {
            const auto value = needValue(arg.c_str());
            if (!value) {
                return std::nullopt;
            }
            try {
                const long port = std::stol(*value);
                if (port <= 0 || port > 65535) {
                    throw std::invalid_argument("port out of range");
                }
                options.httpPort = static_cast<uint16_t>(port);
            } catch (const std::exception&) {
                std::cerr << "Invalid port: " << *value << '\n';
                return std::nullopt;
            }
        } else {
            std::cerr << "Unknown option: " << arg << '\n';
            printUsage(argv[0]);
            return std::nullopt;
        }
    }

    return options;
}

bool writeCatalogFile(const std::filesystem::path& home, const std::string& json) {
    const std::filesystem::path output = home / ".media_files";
    std::ofstream out(output);
    if (!out) {
        std::cerr << "Failed to write " << output << '\n';
        return false;
    }
    out << json;
    std::cout << "Updated " << output << '\n';
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    const auto options = parseArgs(argc, argv);
    if (!options) {
        return argc > 1 && std::string(argv[1]) == "--help" ? 0 : 1;
    }

    const std::filesystem::path home = defaultHomeDirectory();
    MediaScanner scanner(options->scanPath);

    std::unique_ptr<HttpServer> httpServer;
    if (options->httpMode) {
        httpServer = std::make_unique<HttpServer>(options->httpPort, "{}");
        httpServer->start();
    }

    std::cout << "Scanning: " << options->scanPath
              << " every " << options->interval.count() << "s\n";

    while (true) {
        const MediaCatalog catalog = scanner.scan();
        const std::string json = buildMediaJson(catalog);

        if (options->httpMode) {
            httpServer->updatePayload(json);
            std::cout << "HTTP payload refreshed (" << catalog.audio.size() << " audio, "
                      << catalog.video.size() << " video, " << catalog.images.size()
                      << " images)\n";
        } else {
            writeCatalogFile(home, json);
        }

        std::this_thread::sleep_for(options->interval);
    }

    return 0;
}
