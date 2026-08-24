// ============================================================
// 桌面宠物机器人 —— ESP32 控制端主程序（大脑）
// 功能：WiFi 联网 + HTTP 网页控制 + DeepSeek AI 自然语言控制
// 通信：串口 9600，向 STM32 下发单字节动作指令（0x29~0x50）
// 接线：GPIO7(TX) -> STM32 PA10 (USART1_RX)，GND 共地（必须）
// 网页：手机访问 http://<ESP32_IP>（IP 见串口日志或 OLED 第1页）
// ============================================================

#include "src/wifi/wifi_manager.h"   // WiFi 模块
#include "src/oled/oled_manager.h"     // OLED 模块
#include "src/ntp/ntp_manager.h"       // NTP 时间模块
#include "src/button/button_manager.h" // 按钮模块
#include "src/uart/uart_manager.h"     // STM32 串口互通模块
#include <WiFiClientSecure.h>          // HTTPS 客户端（连 DeepSeek 443 端口）
#include <HTTPClient.h>                // 简化 HTTP 请求
#include <ArduinoJson.h>               // JSON 解析（库管理器安装 ArduinoJson）
#include <ESPAsyncWebServer.h>         // 异步 WebServer（HTTP 版）
#include "web/web_page.h"              // 网页前端（HTML/CSS/JS），独立封装在 web/ 目录
#include "secrets.h"                   // WiFi 与 DeepSeek API Key（gitignore 保护）

// 使用 HTTP（AsyncWebServer）监听 80，手机浏览器直接访问 http://IP
AsyncWebServer server(80);

// ============ 桌面宠物动作指令映射表 ============
// 对齐 STM32 USART1 语音模块协议：单字节 ASCII 指令 0x29~0x50
struct CmdMap {
    const char* name;   // 动作名（网页按钮 / AI 输出用）
    uint8_t     byte;   // 发给 STM32 的单字节指令
};

static const CmdMap CMD_TABLE[] = {
    {"relax",       0x29}, // 放松趴下
    {"squat",       0x30}, // 蹲下
    {"stand",       0x31}, // 直立
    {"lie",         0x32}, // 趴下
    {"walk",        0x33}, // 前进
    {"back",        0x34}, // 后退
    {"left",        0x35}, // 左转
    {"right",       0x36}, // 右转
    {"waggle",      0x37}, // 摇摆
    {"speed_up",    0x38}, // 减少移动延迟（加速）
    {"swing_up",    0x39}, // 减少摇摆延迟（加速）
    {"tail",        0x40}, // 摇尾巴
    {"jump_f",      0x41}, // 向前跳
    {"jump_b",      0x42}, // 向后跳
    {"greet",       0x43}, // 打招呼
    {"light_on",    0x44}, // 开启灯光
    {"light_off",   0x45}, // 关闭灯光
    {"breath_on",   0x46}, // 开启呼吸灯
    {"breath_off",  0x47}, // 关闭呼吸灯
    {"stretch",     0x48}, // 伸懒腰
    {"leg_stretch", 0x49}, // 拉伸腿
    {"battery",     0x50}, // 显示电量
};
#define CMD_NUM (sizeof(CMD_TABLE) / sizeof(CMD_TABLE[0]))

// 动作名 -> 字节；找不到返回 0（0 无对应动作，STM32 端不匹配任何分支，忽略）
static uint8_t cmdToByte(const String &name) {
    for (size_t i = 0; i < CMD_NUM; i++) {
        if (name == CMD_TABLE[i].name) return CMD_TABLE[i].byte;
    }
    return 0;
}

// 把字符串转义成合法 JSON 字符串内容（防止引号/反斜杠/换行破坏请求体导致 400）
String jsonEscape(const String& s) {
    String o = "";
    o.reserve(s.length() + 8);
    for (unsigned int i = 0; i < s.length(); i++) {
        char c = s[i];
        switch (c) {
            case '"':  o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\b': o += "\\b";  break;
            case '\f': o += "\\f";  break;
            case '\n': o += "\\n";  break;
            case '\r': o += "\\r";  break;
            case '\t': o += "\\t";  break;
            default:
                if ((uint8_t)c < 0x20) { o += "\\u" + String((uint8_t)c, HEX); }
                else o += c;
        }
    }
    return o;
}

#define BUTTON_PIN 4   // 按钮接 GPIO4（另一端接 GND）

int page = 0;          // 当前显示页面：0=标题, 1=WiFi信息, 2=时间, 3=STM32数据
const int PAGE_MAX = 3;

String stm32Line = ""; // 最近从 STM32 收到的一行（桌面宠物为单向通信，通常为空）

// 根据当前页面刷新 OLED
void showPage() {
    oledClear();
    oledPrintLine(0, "ESP32 WiFi", 2);

    if (page == 0) {
        oledPrintLine(2, "Page: Title", 1);
        oledPrintLine(3, "Press to switch", 1);
    } else if (page == 1) {
        oledPrintLine(2, ("IP:" + WiFi.localIP().toString()).c_str(), 1);
        int rssi = WiFi.RSSI();
        oledPrintLine(3, ("RSSI:" + String(rssi) + "dBm").c_str(), 1);
    } else if (page == 2) {
        char buf[32];
        ntpGetTimeString(buf, sizeof(buf));
        oledPrintLine(2, "Time:", 1);
        oledPrintLine(3, buf, 1);
    } else if (page == 3) {
        oledPrintLine(2, "From STM32:", 1);
        oledPrintLine(3, stm32Line.c_str(), 1);
    }
    oledUpdate();
}

// 处理 /status 请求：网页每秒轮询此接口，显示最近收到的 STM32 数据
void handleStatus(AsyncWebServerRequest *request) {
    request->send(200, "text/plain", stm32Line);
}

// 处理 /cmd?name=walk：发送单字节动作指令给桌面宠物
void handleCmd(AsyncWebServerRequest *request) {
    String name = request->getParam("name")->value();
    uint8_t b = cmdToByte(name);
    if (b == 0) {
        request->send(200, "text/plain", "未知指令: " + name);
        return;
    }
    uartWrite(b);
    Serial.print("[->STM32] 0x");
    Serial.println(b, HEX);
    request->send(200, "text/plain", "OK " + name);
}

// 处理 /ask?q=用户自然语言：调用 DeepSeek，把回复解析成宠物动作 JSON 并执行
void handleAsk(AsyncWebServerRequest *request) {
    String q = request->getParam("q")->value();         // 读取用户说的话/文字
    if (q.length() == 0) { request->send(200, "text/plain", "empty"); return; }

    // 1) 构造请求体 JSON：system 约定输出 {"actions":[...]} 动作数组
    //    动作 cmd 与上方 CMD_TABLE 一一对应
    String body = "{\"model\":\"deepseek-chat\",\"messages\":["
                  "{\"role\":\"system\",\"content\":\"你是桌面宠物控制助手。只输出一个 JSON 对象：{\\\"actions\\\":[...]}。"
                  "每个 action 是以下之一："
                  "{\\\"cmd\\\":\\\"relax\\\"}(放松趴下)、{\\\"cmd\\\":\\\"squat\\\"}(蹲下)、{\\\"cmd\\\":\\\"stand\\\"}(直立)、"
                  "{\\\"cmd\\\":\\\"lie\\\"}(趴下)、{\\\"cmd\\\":\\\"walk\\\"}(前进)、{\\\"cmd\\\":\\\"back\\\"}(后退)、"
                  "{\\\"cmd\\\":\\\"left\\\"}(左转)、{\\\"cmd\\\":\\\"right\\\"}(右转)、{\\\"cmd\\\":\\\"waggle\\\"}(摇摆)、"
                  "{\\\"cmd\\\":\\\"tail\\\"}(摇尾巴)、{\\\"cmd\\\":\\\"jump_f\\\"}(向前跳)、{\\\"cmd\\\":\\\"jump_b\\\"}(向后跳)、"
                  "{\\\"cmd\\\":\\\"greet\\\"}(打招呼)、{\\\"cmd\\\":\\\"stretch\\\"}(伸懒腰)、{\\\"cmd\\\":\\\"leg_stretch\\\"}(拉伸腿)、"
                  "{\\\"cmd\\\":\\\"light_on\\\"}(开灯)、{\\\"cmd\\\":\\\"light_off\\\"}(关灯)、"
                  "{\\\"cmd\\\":\\\"breath_on\\\"}(呼吸灯开)、{\\\"cmd\\\":\\\"breath_off\\\"}(呼吸灯关)、"
                  "{\\\"cmd\\\":\\\"battery\\\"}(显示电量)、{\\\"cmd\\\":\\\"speed_up\\\"}(移动加速)、{\\\"cmd\\\":\\\"swing_up\\\"}(摇摆加速)、"
                  "{\\\"cmd\\\":\\\"wait\\\",\\\"ms\\\":毫秒}(停顿，不超过10000)。"
                  "根据用户指令输出对应动作，支持多个动作组合。不要输出任何解释文字，只输出 JSON。\"},"
                  "{\"role\":\"user\",\"content\":\"" + jsonEscape(q) + "\"}]}";

    // 2) HTTPS 客户端（测试期跳过证书校验；正式用应校验证书）
    WiFiClientSecure client;
    client.setInsecure();                           // 跳过证书校验（仅测试）

    HTTPClient https;
    https.setTimeout(10000);                        // 10 秒超时，避免校园网抽风时 ESP32 永久卡死
    https.begin(client, "https://api.deepseek.com/v1/chat/completions");
    https.addHeader("Content-Type", "application/json");
    https.addHeader("Authorization", "Bearer " DEEPSEEK_API_KEY);

    // 3) 发送 POST
    int code = https.POST(body);
    String resp = "";
    if (code == 200) {
        resp = https.getString();                  // 拿到 DeepSeek 原始 JSON
    } else {
        String errBody = https.getString();
        Serial.println("[DeepSeek] HTTP " + String(code));
        Serial.println("[DeepSeek] REQ: " + body);
        Serial.println("[DeepSeek] ERR: " + errBody);
        request->send(200, "text/plain", "HTTP " + String(code) + " " + errBody);
        https.end();
        return;
    }
    https.end();

    // 4) 从响应 JSON 提取 content 字段（AI 返回的 JSON 文本）
    String content = "";
    JsonDocument doc;                                // ArduinoJson 7：自动管理内存
    DeserializationError err = deserializeJson(doc, resp);
    if (!err && doc["choices"][0]["message"]["content"].is<String>()) {
        content = doc["choices"][0]["message"]["content"].as<String>();
    } else {
        request->send(200, "text/plain", "解析失败");
        return;
    }

    // 5) 解析 content 里的 {"actions":[...]}，逐条执行
    JsonDocument actDoc;                             // ArduinoJson 7：自动管理内存
    String executed = "";                            // 记录实际执行的指令，回显用
    if (!deserializeJson(actDoc, content)) {
        JsonArray actions = actDoc["actions"];
        for (JsonObject a : actions) {
            const char* cmd = a["cmd"] | "";
            if (strcmp(cmd, "wait") == 0) {
                int ms = a["ms"] | 0;
                if (ms > 10000) ms = 10000;          // 限幅，避免长阻塞
                delay(ms);                           // 停顿（等待上一条动作完成）
                executed += "WAIT:" + String(ms) + " ";
            } else {
                uint8_t b = cmdToByte(cmd);
                if (b != 0) {
                    uartWrite(b);
                    executed += String(cmd) + " ";
                } else {
                    executed += "?" + String(cmd) + " ";
                }
            }
        }
    } else {
        request->send(200, "text/plain", "动作解析失败:" + content);
        return;
    }

    // 6) 回显实际执行的指令
    request->send(200, "text/plain", "已执行: " + executed);
}

// 处理根路径 / ：返回 web/web_page.h 中定义的网页
void handleRoot(AsyncWebServerRequest *request) {
    request->send(200, "text/html", WEB_PAGE);   // 以 HTML 类型返回给浏览器
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    buttonInit(BUTTON_PIN);
    uartInit(9600);   // 对齐桌面宠物 STM32 USART1（原离线语音模块）

    if (oledInit()) {
        showPage();
    }

    if (connectWiFi()) {
        printWiFiInfo();
        ntpInit();
        showPage();   // 连上后刷新一次（IP/时间才有值）

        // —— 注册路由 ——
        server.on("/", handleRoot);        // 注册根路径 → 返回控制网页
        server.on("/cmd", handleCmd);      // 注册 /cmd → 宠物动作单字节指令
        server.on("/status", handleStatus);// 注册 /status → 回显查询
        server.on("/ask", handleAsk);      // 注册 /ask → DeepSeek 文字控制
        server.begin();                    // 启动 HTTP WebServer，监听 80 端口
        Serial.println("HTTP WebServer started @ http://" + WiFi.localIP().toString());
    } else {
        oledPrintLine(2, "WiFi FAIL", 1);
        oledUpdate();
    }
}

void loop() {
    keepWiFiAlive();        // 每 5 秒检查/重连
    // AsyncWebServer 在后台任务中自动处理请求，无需 server.handleClient()

    // 按钮切换页面
    if (buttonPressed())
    {

page++;
if (page > PAGE_MAX)
    page = 0;
Serial.print("切换到页面: ");
Serial.println(page);
showPage();
    }

    // 页面2实时刷新时间
    if (page == 2) {
        static unsigned long lastT = 0;
        if (millis() - lastT > 1000) {
            lastT = millis();
            char buf[32];
            ntpGetTimeString(buf, sizeof(buf));
            oledClearLine(3, 1);          // 先擦掉第3行旧时间
            oledPrintLine(3, buf, 1);     // 再画新时间
            oledUpdate();
        }
    }

    // —— 接收 STM32 回传（桌面宠物当前为单向通信，通常收不到数据）——
    static String uartBuf = "";
    while (uartAvailable()) {
        int c = uartRead();
        if (c == '\n' || c == '\r') {
            if (uartBuf.length() > 0) {
                stm32Line = uartBuf;
                Serial.print("[STM32] ");
                Serial.println(stm32Line);
                uartBuf = "";
                if (page == 3) showPage();   // 在页面3时实时刷新
            }
        } else {
            uartBuf += (char)c;
        }
    }

    delay(50);   // 主循环轻量延时，按钮响应更跟手
}
