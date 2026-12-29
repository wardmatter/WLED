// Minimal stub for sendspin-cpp's src/esp/client_connection.h when building on WLED.
// Outbound esp_websocket_client connections are disabled (see client_connection_stub.cpp),
// and WLED's prebuilt Arduino-ESP32 core does not ship espressif__esp_websocket_client.
#pragma once

#include <esp_event.h>

typedef struct esp_websocket_client* esp_websocket_client_handle_t;
typedef struct esp_websocket_event_data esp_websocket_event_data_t;
