#include "sim_console.h"

#include <cstring>

#include "esp_console.h"
#include "esp_log.h"
#include "network.h"
#include "sim_command.h"

namespace autopot {

namespace {

const char* TAG = "console";
QueueHandle_t g_queue = nullptr;

int on_command(int argc, char** argv) {
    char line[kConsoleLineMax] = {};
    size_t used = 0;
    for (int i = 0; i < argc && used < sizeof(line) - 1; ++i) {
        if (i > 0) {
            line[used++] = ' ';
        }
        const size_t len = std::strlen(argv[i]);
        const size_t room = sizeof(line) - 1 - used;
        const size_t n = len < room ? len : room;
        std::memcpy(line + used, argv[i], n);
        used += n;
    }
    if (xQueueSend(g_queue, line, 0) != pdTRUE) {
        ESP_LOGW(TAG, "command queue full, dropped: %s", line);
        return 1;
    }
    return 0;
}

void register_command(const char* name, const char* help) {
    esp_console_cmd_t cmd = {};
    cmd.command = name;
    cmd.help = help;
    cmd.func = &on_command;
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd));
}

}  // namespace

void start_sim_console(QueueHandle_t queue) {
    g_queue = queue;
    esp_console_repl_t* repl = nullptr;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = "autopot>";
    repl_config.max_cmdline_length = kConsoleLineMax;
    esp_console_dev_uart_config_t uart_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_uart(&uart_config, &repl_config, &repl));

    register_command("speed", "time-lapse factor: speed <1..3600>");
    register_command("tank", "tank volume: tank <ml> | tank empty | tank full");
    register_command("soil", "set soil reading: soil <mv>");
    register_command("light", "light override: light auto | bright | dark");
    register_command("fault", "inject fault: fault none | moisture | light_sat | light_open");
    register_command("button", "press the refill button (substitute)");
    register_command("status", "print the current state");

    esp_console_cmd_t reset = {};
    reset.command = "wifi_reset";
    reset.help = "forget Wi-Fi and Telegram credentials and restart into BLE provisioning";
    reset.func = [](int /*argc*/, char** /*argv*/) -> int { network_reset_and_restart(); };
    ESP_ERROR_CHECK(esp_console_cmd_register(&reset));

    ESP_ERROR_CHECK(esp_console_start_repl(repl));
    ESP_LOGI(TAG, "sim console ready: %s", kSimCommandHelp);
}

}  // namespace autopot
