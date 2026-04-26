#define _WINSOCK_DEPRECATED_NO_WARNINGS
#pragma execution_character_set("utf-8")
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

namespace fs = std::filesystem;

const int PORT = 8080;
std::string g_books_dir;

std::string wstring_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string str(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &str[0], size, NULL, NULL);
    return str;
}

std::wstring utf8_to_wstring(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    std::wstring wstr(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &wstr[0], size);
    return wstr;
}

std::string url_decode(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '%') {
            if (i + 2 < str.length()) {
                int val = 0;
                char hex[3] = { str[i + 1], str[i + 2], '\0' };
                sscanf_s(hex, "%x", &val);
                result += static_cast<char>(val);
                i += 2;
            }
        }
        else if (str[i] == '+') {
            result += ' ';
        }
        else {
            result += str[i];
        }
    }
    return result;
}

std::map<std::string, std::string> parse_query(const std::string& query) {
    std::map<std::string, std::string> params;
    if (query.empty()) return params;

    size_t pos = 0;
    while (pos < query.length()) {
        size_t amp = query.find('&', pos);
        if (amp == std::string::npos) amp = query.length();

        std::string pair = query.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = url_decode(pair.substr(0, eq));
            std::string value = url_decode(pair.substr(eq + 1));
            params[key] = value;
        }
        pos = amp + 1;
    }
    return params;
}

std::vector<std::string> get_book_list() {
    std::vector<std::string> books;
    try {
        std::wstring books_dir_w = utf8_to_wstring(g_books_dir);
        if (fs::exists(books_dir_w) && fs::is_directory(books_dir_w)) {
            for (const auto& entry : fs::directory_iterator(books_dir_w)) {
                if (entry.is_regular_file() && entry.path().extension() == L".txt") {
                    std::wstring filename_w = entry.path().filename().wstring();
                    std::string filename_utf8 = wstring_to_utf8(filename_w);
                    books.push_back(filename_utf8);
                }
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error reading books directory: " << e.what() << std::endl;
    }
    return books;
}

std::string read_file(const std::wstring& filepath_w) {
    FILE* file = nullptr;
    errno_t err = _wfopen_s(&file, filepath_w.c_str(), L"rb");
    if (err != 0 || file == nullptr) {
        return "";
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    std::string content(size, 0);
    size_t read_count = fread(&content[0], 1, size, file);
    fclose(file);

    if (read_count != (size_t)size) {
        content.resize(read_count);
    }

    return content;
}

std::string html_escape(const std::string& text) {
    std::string result;
    for (char c : text) {
        switch (c) {
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '&': result += "&amp;"; break;
        case '"': result += "&quot;"; break;
        case '\'': result += "&#39;"; break;
        case '\n': result += "<br>"; break;
        default: result += c;
        }
    }
    return result;
}

std::string url_encode(const std::string& str) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;

    for (char c : str) {
        if (isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        }
        else {
            escaped << std::uppercase;
            escaped << '%' << std::setw(2) << int(static_cast<unsigned char>(c));
            escaped << std::nouppercase;
        }
    }
    return escaped.str();
}

std::string generate_home_page() {
    std::vector<std::string> books = get_book_list();

    std::ostringstream html;
    html << "<!DOCTYPE html>" << std::endl;
    html << "<html lang=\"zh-CN\">" << std::endl;
    html << "<head>" << std::endl;
    html << "    <meta charset=\"UTF-8\">" << std::endl;
    html << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">" << std::endl;
    html << "    <title>阅读器 - 书籍列表</title>" << std::endl;
    html << "    <style>" << std::endl;
    html << "        body {" << std::endl;
    html << "            font-family: 'Microsoft YaHei', 'Segoe UI', Arial, sans-serif;" << std::endl;
    html << "            max-width: 800px;" << std::endl;
    html << "            margin: 0 auto;" << std::endl;
    html << "            padding: 20px;" << std::endl;
    html << "            background-color: #f5f5f5;" << std::endl;
    html << "        }" << std::endl;
    html << "        h1 {" << std::endl;
    html << "            text-align: center;" << std::endl;
    html << "            color: #333;" << std::endl;
    html << "            margin-bottom: 30px;" << std::endl;
    html << "        }" << std::endl;
    html << "        .book-list {" << std::endl;
    html << "            list-style: none;" << std::endl;
    html << "            padding: 0;" << std::endl;
    html << "        }" << std::endl;
    html << "        .book-item {" << std::endl;
    html << "            background: white;" << std::endl;
    html << "            margin: 10px 0;" << std::endl;
    html << "            padding: 15px 20px;" << std::endl;
    html << "            border-radius: 8px;" << std::endl;
    html << "            box-shadow: 0 2px 5px rgba(0,0,0,0.1);" << std::endl;
    html << "            transition: transform 0.2s, box-shadow 0.2s;" << std::endl;
    html << "        }" << std::endl;
    html << "        .book-item:hover {" << std::endl;
    html << "            transform: translateY(-2px);" << std::endl;
    html << "            box-shadow: 0 4px 10px rgba(0,0,0,0.15);" << std::endl;
    html << "        }" << std::endl;
    html << "        .book-link {" << std::endl;
    html << "            text-decoration: none;" << std::endl;
    html << "            color: #2c3e50;" << std::endl;
    html << "            font-size: 18px;" << std::endl;
    html << "            font-weight: 500;" << std::endl;
    html << "            display: block;" << std::endl;
    html << "        }" << std::endl;
    html << "        .book-link:hover {" << std::endl;
    html << "            color: #3498db;" << std::endl;
    html << "        }" << std::endl;
    html << "        .empty-message {" << std::endl;
    html << "            text-align: center;" << std::endl;
    html << "            color: #999;" << std::endl;
    html << "            font-style: italic;" << std::endl;
    html << "            padding: 40px;" << std::endl;
    html << "        }" << std::endl;
    html << "    </style>" << std::endl;
    html << "</head>" << std::endl;
    html << "<body>" << std::endl;
    html << "    <h1>我的书架</h1>" << std::endl;

    if (books.empty()) {
        html << "    <p class=\"empty-message\">books文件夹中没有找到txt文件</p>" << std::endl;
    }
    else {
        html << "    <ul class=\"book-list\">" << std::endl;
        for (const auto& book : books) {
            html << "        <li class=\"book-item\">" << std::endl;
            html << "            <a href=\"/read?book=" << url_encode(book) << "\" class=\"book-link\">" << html_escape(book) << "</a>" << std::endl;
            html << "        </li>" << std::endl;
        }
        html << "    </ul>" << std::endl;
    }

    html << "</body>" << std::endl;
    html << "</html>" << std::endl;

    return html.str();
}

std::string generate_read_page(const std::string& book_name,
    const std::string& font_family,
    const std::string& font_color,
    const std::string& bg_color) {

    std::wstring books_dir_w = utf8_to_wstring(g_books_dir);
    std::wstring book_name_w = utf8_to_wstring(book_name);
    std::wstring filepath_w = books_dir_w + L"/" + book_name_w;
    std::string content = read_file(filepath_w);

    std::ostringstream html;
    html << "<!DOCTYPE html>" << std::endl;
    html << "<html lang=\"zh-CN\">" << std::endl;
    html << "<head>" << std::endl;
    html << "    <meta charset=\"UTF-8\">" << std::endl;
    html << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">" << std::endl;
    html << "    <title>" << html_escape(book_name) << " - 阅读器</title>" << std::endl;
    html << "    <style>" << std::endl;
    html << "        body {" << std::endl;
    html << "            font-family: " << font_family << ";" << std::endl;
    html << "            color: " << font_color << ";" << std::endl;
    html << "            background-color: " << bg_color << ";" << std::endl;
    html << "            margin: 0;" << std::endl;
    html << "            padding: 0;" << std::endl;
    html << "            transition: background-color 0.3s, color 0.3s;" << std::endl;
    html << "        }" << std::endl;
    html << "        .header {" << std::endl;
    html << "            position: fixed;" << std::endl;
    html << "            top: 0;" << std::endl;
    html << "            left: 0;" << std::endl;
    html << "            right: 0;" << std::endl;
    html << "            background: rgba(0,0,0,0.8);" << std::endl;
    html << "            color: white;" << std::endl;
    html << "            padding: 10px 20px;" << std::endl;
    html << "            display: flex;" << std::endl;
    html << "            justify-content: space-between;" << std::endl;
    html << "            align-items: center;" << std::endl;
    html << "            z-index: 1000;" << std::endl;
    html << "        }" << std::endl;
    html << "        .header h2 {" << std::endl;
    html << "            margin: 0;" << std::endl;
    html << "            font-size: 16px;" << std::endl;
    html << "            max-width: 60%;" << std::endl;
    html << "            overflow: hidden;" << std::endl;
    html << "            text-overflow: ellipsis;" << std::endl;
    html << "            white-space: nowrap;" << std::endl;
    html << "        }" << std::endl;
    html << "        .settings {" << std::endl;
    html << "            display: flex;" << std::endl;
    html << "            gap: 15px;" << std::endl;
    html << "            align-items: center;" << std::endl;
    html << "        }" << std::endl;
    html << "        .setting-item {" << std::endl;
    html << "            display: flex;" << std::endl;
    html << "            align-items: center;" << std::endl;
    html << "            gap: 5px;" << std::endl;
    html << "        }" << std::endl;
    html << "        .setting-item label {" << std::endl;
    html << "            font-size: 12px;" << std::endl;
    html << "            cursor: pointer;" << std::endl;
    html << "        }" << std::endl;
    html << "        .setting-item select," << std::endl;
    html << "        .setting-item input[type=\"color\"] {" << std::endl;
    html << "            cursor: pointer;" << std::endl;
    html << "            border: none;" << std::endl;
    html << "            border-radius: 3px;" << std::endl;
    html << "            padding: 2px 5px;" << std::endl;
    html << "        }" << std::endl;
    html << "        .setting-item input[type=\"color\"] {" << std::endl;
    html << "            width: 30px;" << std::endl;
    html << "            height: 25px;" << std::endl;
    html << "            padding: 0;" << std::endl;
    html << "        }" << std::endl;
    html << "        .back-link {" << std::endl;
    html << "            color: #3498db;" << std::endl;
    html << "            text-decoration: none;" << std::endl;
    html << "            font-size: 14px;" << std::endl;
    html << "        }" << std::endl;
    html << "        .back-link:hover {" << std::endl;
    html << "            text-decoration: underline;" << std::endl;
    html << "        }" << std::endl;
    html << "        .content {" << std::endl;
    html << "            padding: 80px 20px 40px;" << std::endl;
    html << "            max-width: 800px;" << std::endl;
    html << "            margin: 0 auto;" << std::endl;
    html << "            line-height: 1.8;" << std::endl;
    html << "            font-size: 18px;" << std::endl;
    html << "        }" << std::endl;
    html << "        .empty-content {" << std::endl;
    html << "            text-align: center;" << std::endl;
    html << "            font-style: italic;" << std::endl;
    html << "            margin-top: 100px;" << std::endl;
    html << "        }" << std::endl;
    html << "    </style>" << std::endl;
    html << "</head>" << std::endl;
    html << "<body>" << std::endl;
    html << "    <div class=\"header\">" << std::endl;
    html << "        <h2>" << html_escape(book_name) << "</h2>" << std::endl;
    html << "        <div class=\"settings\">" << std::endl;
    html << "            <div class=\"setting-item\">" << std::endl;
    html << "                <label for=\"font-select\">字体:</label>" << std::endl;
    html << "                <select id=\"font-select\">" << std::endl;
    html << "                    <option value=\"Microsoft YaHei, Segoe UI, Arial, sans-serif\"" << (font_family.find("Microsoft YaHei") != std::string::npos ? " selected" : "") << ">微软雅黑</option>" << std::endl;
    html << "                    <option value=\"SimSun, 宋体, serif\"" << (font_family.find("SimSun") != std::string::npos ? " selected" : "") << ">宋体</option>" << std::endl;
    html << "                    <option value=\"KaiTi, 楷体, serif\"" << (font_family.find("KaiTi") != std::string::npos ? " selected" : "") << ">楷体</option>" << std::endl;
    html << "                    <option value=\"SimHei, 黑体, sans-serif\"" << (font_family.find("SimHei") != std::string::npos ? " selected" : "") << ">黑体</option>" << std::endl;
    html << "                    <option value=\"Times New Roman, Times, serif\"" << (font_family.find("Times New Roman") != std::string::npos ? " selected" : "") << ">Times New Roman</option>" << std::endl;
    html << "                    <option value=\"Courier New, Courier, monospace\"" << (font_family.find("Courier New") != std::string::npos ? " selected" : "") << ">Courier New</option>" << std::endl;
    html << "                </select>" << std::endl;
    html << "            </div>" << std::endl;
    html << "            <div class=\"setting-item\">" << std::endl;
    html << "                <label for=\"color-select\">字体颜色:</label>" << std::endl;
    html << "                <input type=\"color\" id=\"color-select\" value=\"" << font_color << "\">" << std::endl;
    html << "            </div>" << std::endl;
    html << "            <div class=\"setting-item\">" << std::endl;
    html << "                <label for=\"bg-select\">背景颜色:</label>" << std::endl;
    html << "                <input type=\"color\" id=\"bg-select\" value=\"" << bg_color << "\">" << std::endl;
    html << "            </div>" << std::endl;
    html << "            <a href=\"/\" class=\"back-link\">返回书架</a>" << std::endl;
    html << "        </div>" << std::endl;
    html << "    </div>" << std::endl;
    html << "    <div class=\"content\">" << std::endl;

    if (content.empty()) {
        html << "        <p class=\"empty-content\">无法读取文件内容或文件为空</p>" << std::endl;
    }
    else {
        html << "        " << html_escape(content) << std::endl;
    }

    html << "    </div>" << std::endl;
    html << "    <script>" << std::endl;
    html << "        const fontSelect = document.getElementById('font-select');" << std::endl;
    html << "        const colorSelect = document.getElementById('color-select');" << std::endl;
    html << "        const bgSelect = document.getElementById('bg-select');" << std::endl;
    html << "        const body = document.body;" << std::endl;
    html << std::endl;
    html << "        function applySettings() {" << std::endl;
    html << "            const savedFont = localStorage.getItem('reader-font');" << std::endl;
    html << "            const savedColor = localStorage.getItem('reader-color');" << std::endl;
    html << "            const savedBg = localStorage.getItem('reader-bg');" << std::endl;
    html << std::endl;
    html << "            if (savedFont) {" << std::endl;
    html << "                fontSelect.value = savedFont;" << std::endl;
    html << "                body.style.fontFamily = savedFont;" << std::endl;
    html << "            }" << std::endl;
    html << "            if (savedColor) {" << std::endl;
    html << "                colorSelect.value = savedColor;" << std::endl;
    html << "                body.style.color = savedColor;" << std::endl;
    html << "            }" << std::endl;
    html << "            if (savedBg) {" << std::endl;
    html << "                bgSelect.value = savedBg;" << std::endl;
    html << "                body.style.backgroundColor = savedBg;" << std::endl;
    html << "            }" << std::endl;
    html << "        }" << std::endl;
    html << std::endl;
    html << "        fontSelect.addEventListener('change', function() {" << std::endl;
    html << "            body.style.fontFamily = this.value;" << std::endl;
    html << "            localStorage.setItem('reader-font', this.value);" << std::endl;
    html << "        });" << std::endl;
    html << std::endl;
    html << "        colorSelect.addEventListener('input', function() {" << std::endl;
    html << "            body.style.color = this.value;" << std::endl;
    html << "            localStorage.setItem('reader-color', this.value);" << std::endl;
    html << "        });" << std::endl;
    html << std::endl;
    html << "        bgSelect.addEventListener('input', function() {" << std::endl;
    html << "            body.style.backgroundColor = this.value;" << std::endl;
    html << "            localStorage.setItem('reader-bg', this.value);" << std::endl;
    html << "        });" << std::endl;
    html << std::endl;
    html << "        applySettings();" << std::endl;
    html << "    </script>" << std::endl;
    html << "</body>" << std::endl;
    html << "</html>" << std::endl;

    return html.str();
}

std::string build_http_response(const std::string& content,
    const std::string& content_type = "text/html; charset=utf-8",
    int status_code = 200) {

    std::ostringstream response;

    std::string status_text;
    switch (status_code) {
    case 200: status_text = "OK"; break;
    case 404: status_text = "Not Found"; break;
    case 400: status_text = "Bad Request"; break;
    default: status_text = "OK";
    }

    response << "HTTP/1.1 " << status_code << " " << status_text << "\r\n";
    response << "Content-Type: " << content_type << "\r\n";
    response << "Content-Length: " << content.length() << "\r\n";
    response << "Connection: close\r\n";
    response << "Server: SimpleReader/1.0\r\n";
    response << "\r\n";
    response << content;

    return response.str();
}

std::string generate_404_page() {
    std::ostringstream html;
    html << "<!DOCTYPE html>" << std::endl;
    html << "<html lang=\"zh-CN\">" << std::endl;
    html << "<head>" << std::endl;
    html << "    <meta charset=\"UTF-8\">" << std::endl;
    html << "    <title>404 - 页面未找到</title>" << std::endl;
    html << "    <style>" << std::endl;
    html << "        body {" << std::endl;
    html << "            font-family: 'Microsoft YaHei', sans-serif;" << std::endl;
    html << "            text-align: center;" << std::endl;
    html << "            padding: 100px;" << std::endl;
    html << "            background-color: #f5f5f5;" << std::endl;
    html << "        }" << std::endl;
    html << "        h1 {" << std::endl;
    html << "            color: #e74c3c;" << std::endl;
    html << "            font-size: 48px;" << std::endl;
    html << "        }" << std::endl;
    html << "        p {" << std::endl;
    html << "            color: #666;" << std::endl;
    html << "            font-size: 18px;" << std::endl;
    html << "        }" << std::endl;
    html << "        a {" << std::endl;
    html << "            color: #3498db;" << std::endl;
    html << "            text-decoration: none;" << std::endl;
    html << "        }" << std::endl;
    html << "        a:hover {" << std::endl;
    html << "            text-decoration: underline;" << std::endl;
    html << "        }" << std::endl;
    html << "    </style>" << std::endl;
    html << "</head>" << std::endl;
    html << "<body>" << std::endl;
    html << "    <h1>404</h1>" << std::endl;
    html << "    <p>页面未找到</p>" << std::endl;
    html << "    <p><a href=\"/\">返回首页</a></p>" << std::endl;
    html << "</body>" << std::endl;
    html << "</html>" << std::endl;
    return html.str();
}

std::string handle_request(const std::string& request) {
    std::istringstream request_stream(request);
    std::string method, path, protocol;

    if (!(request_stream >> method >> path >> protocol)) {
        return build_http_response(generate_404_page(), "text/html; charset=utf-8", 404);
    }

    std::cout << "[" << method << "] " << path << std::endl;

    if (method != "GET") {
        return build_http_response(generate_404_page(), "text/html; charset=utf-8", 404);
    }

    std::string query_string;
    size_t query_pos = path.find('?');
    if (query_pos != std::string::npos) {
        query_string = path.substr(query_pos + 1);
        path = path.substr(0, query_pos);
    }

    std::map<std::string, std::string> params = parse_query(query_string);

    if (path == "/" || path == "/index" || path == "/index.html") {
        std::string content = generate_home_page();
        return build_http_response(content);
    }
    else if (path == "/read") {
        auto it = params.find("book");
        if (it == params.end()) {
            return build_http_response(generate_404_page(), "text/html; charset=utf-8", 404);
        }

        std::string book_name = it->second;
        std::wstring books_dir_w = utf8_to_wstring(g_books_dir);
        std::wstring book_name_w = utf8_to_wstring(book_name);
        std::wstring filepath_w = books_dir_w + L"/" + book_name_w;

        if (!fs::exists(filepath_w) || !fs::is_regular_file(filepath_w)) {
            return build_http_response(generate_404_page(), "text/html; charset=utf-8", 404);
        }

        std::string font_family = "'Microsoft YaHei', 'Segoe UI', Arial, sans-serif";
        std::string font_color = "#333333";
        std::string bg_color = "#f5f5f5";

        std::string content = generate_read_page(book_name, font_family, font_color, bg_color);
        return build_http_response(content);
    }
    else {
        return build_http_response(generate_404_page(), "text/html; charset=utf-8", 404);
    }
}

int main() {
    char exe_path[MAX_PATH];
    GetModuleFileNameA(NULL, exe_path, MAX_PATH);
    fs::path exe_dir = fs::path(exe_path).parent_path();
    g_books_dir = (exe_dir / "books").string();

    if (!fs::exists(g_books_dir)) {
        std::cout << "警告: books目录不存在，正在创建..." << std::endl;
        fs::create_directory(g_books_dir);
    }

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed" << std::endl;
        return 1;
    }

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    int reuse = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) == SOCKET_ERROR) {
        std::cerr << "setsockopt SO_REUSEADDR failed: " << WSAGetLastError() << std::endl;
    }

    sockaddr_in server_addr;
    ZeroMemory(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed: " << WSAGetLastError() << std::endl;
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Listen failed: " << WSAGetLastError() << std::endl;
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    std::cout << "========================================" << std::endl;
    std::cout << "        阅读器服务已启动" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "程序目录: " << exe_dir << std::endl;
    std::cout << "服务地址: http://localhost:" << PORT << std::endl;
    std::cout << "书籍目录: " << g_books_dir << std::endl;
    std::cout << "按 Ctrl+C 停止服务" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    while (true) {
        sockaddr_in client_addr;
        int client_addr_len = sizeof(client_addr);

        SOCKET client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_addr_len);
        if (client_socket == INVALID_SOCKET) {
            std::cerr << "Accept failed: " << WSAGetLastError() << std::endl;
            continue;
        }

        char ip_buffer[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(client_addr.sin_addr), ip_buffer, INET_ADDRSTRLEN);
        std::cout << "New connection from: " << ip_buffer << ":" << ntohs(client_addr.sin_port) << std::endl;

        const int BUFFER_SIZE = 8192;
        char buffer[BUFFER_SIZE];
        std::string request;

        int bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            request = buffer;

            size_t content_length_pos = request.find("Content-Length:");
            if (content_length_pos != std::string::npos) {
                size_t header_end = request.find("\r\n\r\n");
                if (header_end != std::string::npos) {
                    size_t body_start = header_end + 4;
                    int content_length = 0;
                    sscanf_s(request.c_str() + content_length_pos, "Content-Length: %d", &content_length);

                    int total_body_bytes = (int)request.length() - (int)body_start;
                    while (total_body_bytes < content_length) {
                        bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
                        if (bytes_received <= 0) break;
                        buffer[bytes_received] = '\0';
                        request += buffer;
                        total_body_bytes += bytes_received;
                    }
                }
            }

            std::string response = handle_request(request);

            int bytes_sent = send(client_socket, response.c_str(), (int)response.length(), 0);
            if (bytes_sent == SOCKET_ERROR) {
                std::cerr << "Send failed: " << WSAGetLastError() << std::endl;
            }
        }
        else {
            std::cerr << "Recv failed: " << WSAGetLastError() << std::endl;
        }

        shutdown(client_socket, SD_SEND);
        closesocket(client_socket);
    }

    closesocket(server_socket);
    WSACleanup();

    return 0;
}
