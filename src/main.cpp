#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>
#include <iostream>
#include <fstream>
#include <sstream>

#include "util/status.h"
#include "web/server.h"
#include "net/http.h"
#include "parse/html.h"

namespace {
std::string read_file(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) {
        return std::string();
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
}  // namespace

int main(int argc, char** argv) {
    ::SetConsoleOutputCP(CP_UTF8);

    if (argc == 3) {
        if (std::string(argv[1]) == "--fetch") {
            nc::http::Http http;

            nc::http::HttpResult result = http.get(argv[2]);

            std::cout << "ok=" << result.ok << " status=" << result.status << " content_type=" << result.content_type
                      << " charset=" << result.charset << " bytes=" << result.body.size()
                      << " final_url=" << result.final_url << "\n";

            if (!result.error.empty()) {
                std::cerr << "error: " << result.error << "\n";
            }

            std::cout << result.body.substr(0, 200) << "\n";
            return result.ok ? 0 : 1;
        } else if (std::string(argv[1]) == "--post") {
            nc::http::Http http;
            nc::http::HttpRequest req;
            req.url = argv[2];
            req.method = "POST";
            req.content_type = "application/x-www-form-urlencoded";
            req.body = "test=1";

            nc::http::HttpResult result = http.request(req);

            std::cout << "ok=" << result.ok << " status=" << result.status << " content_type=" << result.content_type
                      << " charset=" << result.charset << " bytes=" << result.body.size()
                      << " final_url=" << result.final_url << "\n";

            if (!result.error.empty()) {
                std::cerr << "error: " << result.error << "\n";
            }

            std::cout << result.body.substr(0, 600) << "\n";
            return result.ok ? 0 : 1;
        } else if (std::string(argv[1]) == "--parse") {
            std::string html_str = read_file(argv[2]);
            if (html_str.empty()) {
                std::cerr << "读不到文件：" << argv[2] << "\n";
                return 1;
            }
            std::vector<nc::parse::Anchor> anchors = nc::parse::find_anchors(html_str);
            int text_count = 0;
            for (auto anchor : anchors) {
                if (!anchor.text.empty()) {
                    text_count++;
                }
            }
            std::cout << "path=" << argv[2] << " bytes=" << html_str.size() << " anchors=" << anchors.size()
                      << " texts=" << text_count << "\n";
            std::cout << "前五条数据：\n";
            for (size_t i = 0; i < 5 && i < anchors.size(); i++) {
                nc::parse::Anchor anchor = anchors[i];
                std::cout << "pos=" << anchor.pos << " href=" << anchor.href << " text=\"" << anchor.text << "\"\n";
            }
            return 0;
        }
    }
    nc::Status st = nc::web::run_hello_server(8787);
    if (!st) {
        std::cerr << st.msg << "\n";
        return 1;
    }

    return 0;
}
