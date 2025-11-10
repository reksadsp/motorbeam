#include <stdio.h> //for basic printf commands
#include <string.h> //for handling strings
#include "freertos/FreeRTOS.h" //for delay, mutexs, semaphores, RTOS operations
#include "esp_system.h" //esp_init functions esp_err_t
#include "esp_wifi.h" //esp_wifi_init functions and Wi-Fi operations
#include "esp_log.h" //for showing logs
#include "esp_event.h" //for Wi-Fi event
#include "nvs_flash.h" //non-volatile storage
#include "lwip/err.h" //light weight ip packets error handling
#include "lwip/sys.h" //system applications for lightweight IP apps
#include "lwip/inet.h" // for ipaddr_addr function
#include "config_local.h" //your local config file

const char *ssid = SSID_DEBUG;
const char *pass = PASS_DEBUG;

int retry_num = 0;
static const char *TAG = "wifi station";

// Static IP Configuration
static esp_netif_ip_info_t ip_info = {
    .ip = {
        .addr = ipaddr_addr("192.168.178.103"),  // Static IP address
    },
    .netmask = {
        .addr = ipaddr_addr("255.255.255.0"), // Subnet Mask
    },
    .gw = {
        .addr = ipaddr_addr("192.168.178.1"),   // Gateway IP address
    }
};

static void wifi_event_handler(void *event_handler_arg, esp_event_base_t event_base, int32_t event_id, void *event_data) {
    if (event_id == WIFI_EVENT_STA_START) {
        printf("WIFI CONNECTING....\n");
    } else if (event_id == WIFI_EVENT_STA_CONNECTED) {
        printf("WiFi CONNECTED\n");
    } else if (event_id == WIFI_EVENT_STA_DISCONNECTED) {
        printf("WiFi lost connection\n");
        if (retry_num < 5) {
            esp_wifi_connect();
            retry_num++;
            printf("Retrying to Connect...\n");
        }
    } else if (event_id == IP_EVENT_STA_GOT_IP) {
        printf("Wifi got IP...\n\n");
        // print ip
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        printf("Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        printf("\n");
    }
}

void wifi_init_sta() {
    // 1. Initialize the network interface
    esp_netif_init();
    esp_event_loop_create_default(); // Create event loop

    // 2. Create default WiFi station interface
    esp_netif_create_default_wifi_sta(); 

    // Static IP Configuration Phase
    esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"); 
    esp_netif_dhcpc_stop(netif);  // Stop DHCP client
    esp_netif_set_ip_info(netif, &ip_info);  // Set static IP, subnet, and gateway

    // WiFi Initialization
    wifi_init_config_t wifi_initiation = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&wifi_initiation);
    
    // Register WiFi event handlers
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL);

    // Set WiFi configuration (SSID and Password)
    wifi_config_t wifi_configuration = {
        .sta = {
            .ssid = "",
            .password = "",
        }
    };
    strcpy((char *)wifi_configuration.sta.ssid, ssid);
    strcpy((char *)wifi_configuration.sta.password, pass);

    // Set WiFi configuration
    esp_wifi_set_config(WIFI_IF_STA, &wifi_configuration);

    // 3. Start WiFi
    esp_wifi_start();
    esp_wifi_set_mode(WIFI_MODE_STA);

    // 4. Connect to WiFi
    esp_wifi_connect();
    printf("wifi_init_softap finished. SSID: %s  password: %s\n", ssid, pass);
}
