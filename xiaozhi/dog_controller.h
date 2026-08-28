#ifndef __DOG_CONTROLLER_H__
#define __DOG_CONTROLLER_H__

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/uart.h"
#include "esp_log.h"
#include "mcp_server.h"

// 桌面宠物机器人动作表（对齐 STM32 USART1 语音模块协议，单字节指令 0x29~0x50）
// 动作名与字节从 robot_dog esp32 端 cmdToByte 映射表复制而来
typedef struct {
    const char* name;   // 动作名（MCP 工具参数，AI 按此选择）
    uint8_t     byte;   // 下发给 STM32 的指令字节
} DogAction;

static const DogAction kDogActions[] = {
    {"relax",       0x29},  // 放松趴下
    {"squat",       0x30},  // 蹲下
    {"stand",       0x31},  // 直立
    {"lie",         0x32},  // 趴下
    {"walk",        0x33},  // 前进
    {"back",        0x34},  // 后退
    {"left",        0x35},  // 左转
    {"right",       0x36},  // 右转
    {"waggle",      0x37},  // 摇摆
    {"speed_up",    0x38},  // 移动加速
    {"swing_up",    0x39},  // 摇摆加速
    {"tail",        0x40},  // 摇尾巴
    {"jump_f",      0x41},  // 向前跳
    {"jump_b",      0x42},  // 向后跳
    {"greet",       0x43},  // 打招呼
    {"light_on",    0x44},  // 开启灯光
    {"light_off",   0x45},  // 关闭灯光
    {"breath_on",   0x46},  // 开启呼吸灯
    {"breath_off",  0x47},  // 关闭呼吸灯
    {"stretch",     0x48},  // 伸懒腰
    {"leg_stretch", 0x49},  // 拉伸腿
    {"battery",     0x50},  // 显示电量
};
#define DOG_ACTION_COUNT (sizeof(kDogActions) / sizeof(kDogActions[0]))

// 动作名 -> 指令字节，找不到返回 0
static uint8_t DogActionToByte(const char* name) {
    for (size_t i = 0; i < DOG_ACTION_COUNT; i++) {
        if (strcmp(kDogActions[i].name, name) == 0) {
            return kDogActions[i].byte;
        }
    }
    return 0;
}

// 桌面宠物机器狗控制器：AI 对话 → MCP 工具 → UART 单字节指令 → STM32 执行动作并回传确认
class DogController {
private:
    static constexpr const char* TAG = "DogController";
    uart_port_t uart_num_;
    volatile uint8_t last_feedback_ = 0;  // 最近一次 STM32 回传的字节

    // 独立接收任务：循环读 STM32 回传数据，不阻塞主线程
    static void FeedbackTask(void* arg) {
        auto* self = static_cast<DogController*>(arg);
        uint8_t buf[16];
        while (true) {
            int len = uart_read_bytes(self->uart_num_, buf, sizeof(buf), pdMS_TO_TICKS(500));
            if (len > 0) {
                self->last_feedback_ = buf[len - 1];  // 取最后一字节（STM32 回传的确认）
                ESP_LOGI(TAG, "Received feedback: 0x%02X", self->last_feedback_);
            }
        }
    }

public:
    DogController(uart_port_t uart_num, gpio_num_t tx_pin, gpio_num_t rx_pin, int baud_rate)
        : uart_num_(uart_num) {
        // UART 初始化（9600 8N1，对齐 STM32 USART1，收发双向）
        uart_config_t uart_config = {
            .baud_rate = baud_rate,
            .data_bits = UART_DATA_8_BITS,
            .parity    = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
            .source_clk = UART_SCLK_DEFAULT,
        };
        ESP_ERROR_CHECK(uart_driver_install(uart_num_, 256, 256, 0, NULL, 0));
        ESP_ERROR_CHECK(uart_param_config(uart_num_, &uart_config));
        ESP_ERROR_CHECK(uart_set_pin(uart_num_, tx_pin, rx_pin, -1, -1));
        ESP_LOGI(TAG, "DogController UART initialized: TX=GPIO%d RX=GPIO%d @ %d baud", tx_pin, rx_pin, baud_rate);

        // 创建接收任务，等待 STM32 回传
        xTaskCreate(FeedbackTask, "dog_feedback", 2048, this, 5, nullptr);

        // 注册 MCP 工具：AI 理解用户语言 → 调用本工具 → UART 下发动作指令
        auto& mcp_server = McpServer::GetInstance();
        mcp_server.AddTool(
            "self.dog.do_action",
            "Execute an action on the desktop pet robot. Available actions: "
            "relax (relax and lie down), squat (squat down), stand (stand up), lie (lie down), "
            "walk (go forward), back (go backward), left (turn left), right (turn right), "
            "waggle (wiggle body), speed_up (move faster), swing_up (wiggle faster), "
            "tail (wag tail), jump_f (jump forward), jump_b (jump backward), "
            "greet (wave hello), light_on (turn on light), light_off (turn off light), "
            "breath_on (turn on breathing light), breath_off (turn off breathing light), "
            "stretch (stretch body), leg_stretch (stretch legs), battery (show battery level)",
            PropertyList({ Property("action", kPropertyTypeString,
                "The action name to execute, e.g. \"walk\", \"tail\", \"jump_f\"") }),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string action = properties["action"].value<std::string>();
                uint8_t cmd = DogActionToByte(action.c_str());
                if (cmd == 0) {
                    return "Unknown action: " + action + ", valid actions: relax, squat, stand, lie, walk, back, left, right, waggle, speed_up, swing_up, tail, jump_f, jump_b, greet, light_on, light_off, breath_on, breath_off, stretch, leg_stretch, battery";
                }
                uart_write_bytes(uart_num_, &cmd, 1);
                ESP_LOGI(TAG, "Sent dog action: %s -> 0x%02X", action.c_str(), cmd);
                return true;
            });

        // 注册回传查询工具：AI 可以确认 STM32 是否收到并执行了指令
        mcp_server.AddTool(
            "self.dog.get_feedback",
            "Get the last action confirmation feedback from the pet robot. "
            "Returns the byte the robot echoed back after receiving an action command, "
            "or 0 if no feedback received yet.",
            PropertyList(),
            [this](const PropertyList& properties) -> ReturnValue {
                if (last_feedback_ == 0) {
                    return "No feedback received yet from the robot";
                }
                char buf[32];
                snprintf(buf, sizeof(buf), "Last robot feedback: 0x%02X", last_feedback_);
                return std::string(buf);
            });
    }
};

#endif // __DOG_CONTROLLER_H__
