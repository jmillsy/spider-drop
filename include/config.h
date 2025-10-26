#pragma once

// Spider Drop Configuration
// This file handles compile-time configuration parameters
// Create your own private_config.ini with the WiFi settings. See private_config.template.ini for an example.

///////////////////// WiFi Configuration /////////////////////

// WiFi Station Mode Settings (connects to your home network)
#ifndef WIFI_SSID_PARAM
#error "Need to define WIFI_SSID_PARAM in private_config.ini - your WiFi network name"
#endif

#ifndef WIFI_PASSWORD_PARAM  
#error "Need to define WIFI_PASSWORD_PARAM in private_config.ini - your WiFi password"
#endif

// Access Point Mode Settings (fallback when WiFi connection fails)
#ifndef AP_SSID_PARAM
#define AP_SSID_PARAM "SpiderDrop-Config"    // Default AP name
#endif

#ifndef AP_PASSWORD_PARAM
#define AP_PASSWORD_PARAM "spider123"         // Default AP password  
#endif

///////////////////// Hardware Configuration /////////////////////
// These could also be made configurable if needed

#ifndef MOTOR_PWM_DUTY
#define MOTOR_PWM_DUTY 200                    // Default motor PWM duty cycle (0-255)
#endif

#ifndef COOLDOWN_DURATION_MS
#define COOLDOWN_DURATION_MS 5000            // Default cooldown period in milliseconds
#endif

#ifndef DEFAULT_FORWARD_TICKS
#define DEFAULT_FORWARD_TICKS 2.5            // Default forward movement in real ticks
#endif

#ifndef DEFAULT_REVERSE_TICKS
#define DEFAULT_REVERSE_TICKS 2.5            // Default reverse movement in real ticks
#endif