#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>
#include <iostream>

#include "util/status.h"
#include "web/server.h"
#include "net/http.h"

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
        }
    }
    nc::Status st = nc::web::run_hello_server(8787);
    if (!st) {
        std::cerr << st.msg << "\n";
        return 1;
    }

    return 0;
}
