#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>

#include "BarChartRenderer.h"
#include "ParkingLotSystem.h"
#include "ScoreBST.h"
#include "ScoreInput.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// 交互式界面由 C++ 自己启动一个只监听本机的 HTTP 服务。
// 浏览器发出的按钮表单最终仍调用 A-1/B-8 原有类，而不是用 JavaScript 重写业务逻辑。
// 因此界面是“浏览器负责显示，C++ 负责处理和保存状态”。
namespace {

constexpr int kPort = 8787;

// 用户输入可能包含 < > 等字符。写入 HTML 前必须转义，防止页面结构被破坏。
std::string escapeHtml(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (char ch : text) {
        switch (ch) {
            case '&': result += "&amp;"; break;
            case '<': result += "&lt;"; break;
            case '>': result += "&gt;"; break;
            case '"': result += "&quot;"; break;
            case '\'': result += "&#39;"; break;
            default: result += ch; break;
        }
    }
    return result;
}

// 将 URL 中的一个十六进制字符转换为 0~15；URL 编码例如 %2C 表示逗号。
int hexValue(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

// GET 表单参数会进行 URL 编码：
// - '+' 还原为空格；
// - '%XX' 还原为原字符。
std::string urlDecode(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '+') {
            result.push_back(' ');
        } else if (text[i] == '%' && i + 2 < text.size()) {
            const int high = hexValue(text[i + 1]);
            const int low = hexValue(text[i + 2]);
            if (high >= 0 && low >= 0) {
                result.push_back(static_cast<char>(high * 16 + low));
                i += 2;
            } else {
                result.push_back(text[i]);
            }
        } else {
            result.push_back(text[i]);
        }
    }
    return result;
}

// 把 "action=demo&plate=GUI001" 解析为键值映射。
// 后续各路由通过 queryValue() 取值，避免手动查找字符串位置。
std::map<std::string, std::string> parseParameters(const std::string& query) {
    std::map<std::string, std::string> params;
    std::size_t start = 0;
    while (start <= query.size()) {
        const std::size_t end = query.find('&', start);
        const std::string pair = query.substr(start, end == std::string::npos
                                                        ? std::string::npos
                                                        : end - start);
        const std::size_t equals = pair.find('=');
        if (equals == std::string::npos) {
            params[urlDecode(pair)] = "";
        } else {
            params[urlDecode(pair.substr(0, equals))] =
                urlDecode(pair.substr(equals + 1));
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return params;
}

// 导出函数先生成完整 HTML 文件；这里再读回文件内容作为 HTTP 响应。
std::string readTextFile(const std::string& fileName) {
    std::ifstream input(fileName, std::ios::binary);
    if (!input) {
        return "<p>无法读取可视化页面。</p>";
    }
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

// TCP send() 不保证一次发送完整内容。
// 循环发送，直到所有响应字节都交给操作系统。
void sendAll(SOCKET socket, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
        const int count = send(socket, data.data() + sent,
                               static_cast<int>(data.size() - sent), 0);
        if (count <= 0) {
            return;
        }
        sent += static_cast<std::size_t>(count);
    }
}

// 顶部导航会高亮当前页面。
std::string navigation(const std::string& active) {
    return "<nav><a class=\"" + std::string(active == "home" ? "active" : "") +
           "\" href=\"/\">首页</a><a class=\"" +
           std::string(active == "a1" ? "active" : "") +
           "\" href=\"/a1\">A-1 停车场</a><a class=\"" +
           std::string(active == "b8" ? "active" : "") +
           "\" href=\"/b8\">B-8 成绩统计</a></nav>";
}

// 统一给所有页面套用相同标题、导航和 CSS，减少重复 HTML。
std::string pageShell(const std::string& title, const std::string& active,
                      const std::string& content) {
    std::ostringstream out;
    out << "<!doctype html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\">"
        << "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        << "<title>" << escapeHtml(title) << "</title><style>"
        << ":root{--bg:#eef3f9;--panel:#fff;--text:#152235;--muted:#62758b;"
        << "--line:#d7e2ee;--blue:#2563a8;--green:#16856f;--amber:#c58a19}"
        << "*{box-sizing:border-box}body{margin:0;background:linear-gradient(150deg,#e8f1fb,#f6f9f6);"
        << "font-family:'Microsoft YaHei','PingFang SC',sans-serif;color:var(--text)}"
        << "header{background:#11263d;color:#fff;padding:18px 28px}"
        << "header h1{margin:0 0 12px;font-size:25px}nav{display:flex;gap:8px;flex-wrap:wrap}"
        << "nav a{color:#d8e9fa;text-decoration:none;padding:8px 14px;border-radius:7px}"
        << "nav a:hover{background:#1c3a59}nav a.active{background:#2a68a8;color:#fff}"
        << "main{max-width:1400px;margin:0 auto;padding:22px}"
        << ".notice{background:#e7f6ef;border:1px solid #9bd8c4;color:#145c4c;"
        << "padding:12px 16px;border-radius:8px;margin-bottom:16px}"
        << ".summary{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin-bottom:16px}"
        << ".metric{background:var(--panel);border:1px solid var(--line);border-radius:9px;padding:14px}"
        << ".metric span{display:block;color:var(--muted);font-size:12px;margin-bottom:5px}"
        << ".metric b{font-size:24px}.toolbar{background:var(--panel);border:1px solid var(--line);"
        << "border-radius:9px;padding:15px;margin-bottom:16px;display:flex;gap:16px;flex-wrap:wrap;align-items:end}"
        << "form{display:flex;gap:8px;flex-wrap:wrap;align-items:end;margin:0}"
        << "label{display:grid;gap:4px;color:var(--muted);font-size:12px}"
        << "input,select,textarea{border:1px solid #b8c8d9;border-radius:6px;padding:8px 10px;"
        << "font:inherit;background:#fff;color:var(--text)}input{width:150px}"
        << "textarea{width:280px;min-height:42px;resize:vertical}"
        << "button,.button{border:0;border-radius:6px;background:var(--blue);color:#fff;padding:9px 13px;"
        << "font:inherit;cursor:pointer;text-decoration:none}button.secondary{background:#5c7187}"
        << "button.danger{background:#b44555}button.green{background:var(--green)}"
        << ".frame{background:var(--panel);border:1px solid var(--line);border-radius:9px;"
        << "overflow:hidden;height:calc(100vh - 360px);min-height:520px}"
        << "iframe{width:100%;height:100%;border:0}.cards{display:grid;grid-template-columns:1fr 1fr;gap:18px}"
        << ".card{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:28px}"
        << ".card h2{margin-top:0}.card p{color:var(--muted);line-height:1.7}"
        << "@media(max-width:900px){.summary{grid-template-columns:1fr 1fr}.cards{grid-template-columns:1fr}"
        << ".frame{height:70vh}.toolbar{align-items:stretch}}"
        << "@media(max-width:560px){main{padding:12px}.summary{grid-template-columns:1fr}}"
        << "</style></head><body><header><h1>" << escapeHtml(title) << "</h1>"
        << navigation(active) << "</header><main>" << content << "</main></body></html>";
    return out.str();
}

// GUI 统一入口需要有可复现的演示成绩，因此在此复制 main.cpp 的演示数据。
void seedScores(scorechart::ScoreBST& tree) {
    tree.clear();
    const int demo[] = {
        55, 58, 61, 62, 64, 65, 66, 68, 70, 71,
        72, 73, 74, 75, 75, 76, 76, 77, 78, 78,
        79, 80, 80, 81, 82, 82, 83, 84, 85, 85,
        86, 87, 87, 88, 89, 90, 90, 91, 92, 92,
        93, 94, 95, 95, 96, 97, 98, 99, 100, 100
    };
    for (int score : demo) {
        tree.add(score);
    }
}

// 首页只负责选择课题，不修改业务对象。
std::string renderHome() {
    std::ostringstream content;
    content << "<div class=\"notice\">选择课题后，所有操作都会直接调用现有 C++ 数据结构，"
            << "页面结果会随操作即时刷新。</div><div class=\"cards\">"
            << "<section class=\"card\"><h2>A-1 立体化停车场管理</h2>"
            << "<p>地上有序表、南北等待队列和地下栈统一管理。支持入场、离场、计费、"
            << "取消等待、时间推进和实时看板。</p>"
            << "<a class=\"button\" href=\"/a1\">进入停车场界面</a></section>"
            << "<section class=\"card\"><h2>B-8 学生成绩条形图统计</h2>"
            << "<p>使用 STL 二叉排序树完成成绩频数统计，支持录入、删除、"
            << "统计摘要、等级分布和条形图。</p>"
            << "<a class=\"button\" href=\"/b8\">进入成绩统计界面</a></section></div>";
    return pageShell("数据结构课程设计交互界面", "home", content.str());
}

// 停车场页面由“操作表单 + iframe 可视化看板”组成。
// 提交表单后刷新外层页面，iframe 再调用 exportDashboard() 获取最新状态。
std::string renderA1(const parking::ParkingLotSystem& parking,
                     const std::string& notice) {
    std::ostringstream content;
    if (!notice.empty()) {
        content << "<div class=\"notice\">" << escapeHtml(notice) << "</div>";
    }
    content << "<div class=\"summary\">"
            << "<div class=\"metric\"><span>地上北区</span><b>"
            << parking.groundNorthCount() << "</b></div>"
            << "<div class=\"metric\"><span>地上南区</span><b>"
            << parking.groundSouthCount() << "</b></div>"
            << "<div class=\"metric\"><span>地下车道车辆</span><b>"
            << parking.undergroundCount() << "</b></div>"
            << "<div class=\"metric\"><span>等待车辆</span><b>"
            << parking.waitingCount() << "</b></div></div>"
            << "<div class=\"toolbar\">"
            << "<form><input type=\"hidden\" name=\"action\" value=\"demo\">"
            << "<button class=\"green\">载入演示数据</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"enter\">"
            << "<label>车牌<input name=\"plate\" required pattern=\"[A-Za-z0-9]{5,12}\"></label>"
            << "<label>入口<select name=\"gate\"><option>N</option><option>S</option></select></label>"
            << "<button>车辆入场</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"exit\">"
            << "<label>离场车牌<input name=\"plate\" required></label>"
            << "<button>离场计费</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"cancel\">"
            << "<label>等待车牌<input name=\"plate\" required></label>"
            << "<button class=\"secondary\">取消等待</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"advance\">"
            << "<label>推进分钟<input name=\"minutes\" type=\"number\" value=\"30\" min=\"1\"></label>"
            << "<button class=\"secondary\">推进时间</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"query\">"
            << "<label>查询车牌<input name=\"plate\" required></label>"
            << "<button class=\"secondary\">查询</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"reset\">"
            << "<button class=\"danger\">清空系统</button></form></div>"
            << "<div class=\"frame\"><iframe title=\"停车场实时看板\" src=\"/a1view\"></iframe></div>";
    return pageShell("A-1 立体化停车场管理", "a1", content.str());
}

// 成绩页面同样由表单和图表 iframe 组成。
// 删除、添加或清空后，iframe 重新调用 saveVisualHtml()。
std::string renderB8(const scorechart::ScoreBST& tree,
                     const std::string& notice) {
    std::ostringstream content;
    if (!notice.empty()) {
        content << "<div class=\"notice\">" << escapeHtml(notice) << "</div>";
    }
    content << "<div class=\"summary\">"
            << "<div class=\"metric\"><span>样本数</span><b>"
            << tree.totalCount() << "</b></div>"
            << "<div class=\"metric\"><span>不同分值</span><b>"
            << tree.distinctCount() << "</b></div>"
            << "<div class=\"metric\"><span>平均分</span><b>"
            << (tree.empty() ? "0.00" : std::to_string(tree.average()).substr(0, 5))
            << "</b></div>"
            << "<div class=\"metric\"><span>及格率</span><b>"
            << (tree.empty() ? "0.0" : std::to_string(tree.passRate(60)).substr(0, 4))
            << "%</b></div></div>"
            << "<div class=\"toolbar\">"
            << "<form><input type=\"hidden\" name=\"action\" value=\"demo\">"
            << "<button class=\"green\">载入演示成绩</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"add\">"
            << "<label>成绩（空格或逗号分隔）<textarea name=\"scores\" required></textarea></label>"
            << "<button>添加成绩</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"remove\">"
            << "<label>删除分数<input name=\"score\" type=\"number\" min=\"0\" max=\"100\"></label>"
            << "<button class=\"secondary\">删除一个</button></form>"
            << "<form><input type=\"hidden\" name=\"action\" value=\"clear\">"
            << "<button class=\"danger\">清空成绩</button></form></div>"
            << "<div class=\"frame\"><iframe title=\"成绩统计图表\" src=\"/b8view\"></iframe></div>";
    return pageShell("B-8 学生成绩条形图统计", "b8", content.str());
}

// 找不到参数时返回空字符串，简化各 action 分支处理。
std::string queryValue(const std::map<std::string, std::string>& params,
                       const std::string& key) {
    const auto it = params.find(key);
    return it == params.end() ? "" : it->second;
}

}  // namespace

int main() {
    // 1. 初始化 Windows Socket，并创建导出可视化时使用的 gui 目录。
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    std::filesystem::create_directories("gui");

    parking::ParkingLotSystem parking;
    scorechart::ScoreBST scores;
    std::string noticeA;
    std::string noticeB;
    std::mutex stateMutex;

    // 2. 创建只监听 127.0.0.1 的 TCP 服务，外部电脑无法访问该界面。
    const SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) {
        std::cerr << "socket failed\n";
        WSACleanup();
        return 1;
    }

    const BOOL reuse = TRUE;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(kPort);

    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) ==
        SOCKET_ERROR) {
        std::cerr << "Port " << kPort << " is unavailable.\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }
    if (listen(server, 8) == SOCKET_ERROR) {
        std::cerr << "listen failed\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }

    // 3. 服务启动后输出地址，并调用 ShellExecute 打开默认浏览器。
    const std::string url = "http://127.0.0.1:" + std::to_string(kPort) + "/";
    std::cout << "Interactive GUI server started: " << url << '\n';
    std::cout << "Close this window to stop the server.\n";
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);

    // 4. 主线程只负责接受连接；每个客户端交给独立线程。
    // 这样浏览器建立空闲连接时，不会阻塞用户的实际按钮请求。
    while (true) {
        sockaddr_in clientAddress{};
        int clientLength = sizeof(clientAddress);
        const SOCKET client = accept(
            server, reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (client == INVALID_SOCKET) {
            continue;
        }

        // 5. 所有 A-1/B-8 状态共用一个互斥锁。
        // 多个请求同时到达时串行修改数据，避免容器在遍历过程中被另一线程改写。
        std::thread([client, &parking, &scores, &noticeA, &noticeB, &stateMutex]() {
            std::lock_guard<std::mutex> lock(stateMutex);
            char buffer[16384]{};
            const int received = recv(client, buffer, sizeof(buffer) - 1, 0);
            std::string body;
            int statusCode = 200;
            std::string statusText = "OK";

            if (received > 0) {
                buffer[received] = '\0';
                const std::string request(buffer);
                const std::size_t lineEnd = request.find("\r\n");
                const std::string firstLine = request.substr(0, lineEnd);
                std::istringstream requestLine(firstLine);
                std::string method;
                std::string target;
                std::string version;
                requestLine >> method >> target >> version;

                const std::size_t question = target.find('?');
                const std::string path = target.substr(0, question);
                const std::string query = question == std::string::npos
                                              ? ""
                                              : target.substr(question + 1);
                const auto params = parseParameters(query);

                // 6. 只允许 GET。表单参数位于 URL 查询字符串中。
                if (method != "GET") {
                    statusCode = 405;
                    statusText = "Method Not Allowed";
                    body = "<h1>405 Method Not Allowed</h1>";
                } else if (path == "/") {
                    body = renderHome();
                } else if (path == "/a1view") {
                    // 先由 ParkingLotSystem 生成最新 HTML，再把文件内容返回 iframe。
                    if (!parking.exportDashboard("gui/a1_live.html")) {
                        body = "<h1>Unable to generate dashboard</h1>";
                    } else {
                        body = readTextFile("gui/a1_live.html");
                    }
                } else if (path == "/b8view") {
                    // 同样复用 ScoreBST 和 BarChartRenderer，不复制统计算法。
                    std::string message;
                    if (!scorechart::BarChartRenderer::saveVisualHtml(
                            scores, "gui/b8_live.html", message)) {
                        body = "<h1>" + escapeHtml(message) + "</h1>";
                    } else {
                        body = readTextFile("gui/b8_live.html");
                    }
                } else if (path == "/a1") {
                    // A-1 路由：解析 action，然后调用 ParkingLotSystem 的公共接口。
                    const std::string action = queryValue(params, "action");
                    char message[256];
                    if (action == "demo") {
                        parking.seedDemoData();
                        noticeA = "演示停车数据已载入。";
                    } else if (action == "enter") {
                        const std::string plate = queryValue(params, "plate");
                        const std::string gate = queryValue(params, "gate");
                        parking.enterVehicle(plate.c_str(),
                                             gate.empty() ? 'N' : gate[0],
                                             parking.clock(), message, 256);
                        noticeA = message;
                    } else if (action == "exit") {
                        const std::string plate = queryValue(params, "plate");
                        parking::Vehicle removed;
                        int duration = 0;
                        int fee = 0;
                        parking.exitVehicle(plate.c_str(), parking.clock(),
                                            removed, duration, fee, message, 256);
                        noticeA = message;
                    } else if (action == "cancel") {
                        const std::string plate = queryValue(params, "plate");
                        parking::Vehicle removed;
                        noticeA = parking.cancelWaiting(plate.c_str(), removed)
                                      ? "等待车辆已离开。"
                                      : "未找到等待车辆。";
                    } else if (action == "advance") {
                        const int minutes = std::atoi(queryValue(params, "minutes").c_str());
                        parking.advanceClock(minutes > 0 ? minutes : 1);
                        noticeA = "虚拟时间已推进。";
                    } else if (action == "query") {
                        const std::string plate = queryValue(params, "plate");
                        const parking::Vehicle* vehicle =
                            parking.queryVehicle(plate.c_str());
                        if (vehicle == nullptr) {
                            noticeA = "未找到该车辆。";
                        } else {
                            noticeA = std::string("车辆 ") + vehicle->plate +
                                      "，区域 " + vehicle->level;
                        }
                    } else if (action == "reset") {
                        parking.reset();
                        noticeA = "停车场已清空。";
                    }
                    body = renderA1(parking, noticeA);
                } else if (path == "/b8") {
                    // B-8 路由：输入模块先解析，统计树再判断 0~100 范围。
                    const std::string action = queryValue(params, "action");
                    if (action == "demo") {
                        seedScores(scores);
                        noticeB = "50 个演示成绩已载入。";
                    } else if (action == "add") {
                        std::vector<int> values;
                        std::vector<int> invalid;
                        scorechart::ScoreInput::parseLine(
                            queryValue(params, "scores"), values, invalid);
                        int added = 0;
                        for (int value : values) {
                            if (scores.add(value)) {
                                ++added;
                            }
                        }
                        noticeB = "成功添加 " + std::to_string(added) + " 个成绩。";
                    } else if (action == "remove") {
                        const int score = std::atoi(queryValue(params, "score").c_str());
                        noticeB = scores.removeOne(score) ? "成绩已删除。" : "未找到该成绩。";
                    } else if (action == "clear") {
                        scores.clear();
                        noticeB = "成绩已清空。";
                    }
                    body = renderB8(scores, noticeB);
                } else {
                    statusCode = 404;
                    statusText = "Not Found";
                    body = pageShell("页面不存在", "home",
                                     "<h1>404</h1><p>页面不存在。</p>");
                }
            }

            // 7. 生成标准 HTTP 响应。Content-Length 使用字节数，支持中文字符。
            std::ostringstream response;
            response << "HTTP/1.1 " << statusCode << ' ' << statusText << "\r\n"
                     << "Content-Type: text/html; charset=utf-8\r\n"
                     << "Cache-Control: no-store\r\n"
                     << "Content-Length: " << body.size() << "\r\n"
                     << "Connection: close\r\n\r\n"
                     << body;
            sendAll(client, response.str());
            closesocket(client);
        }).detach();
    }

    closesocket(server);
    WSACleanup();
    return 0;
}

