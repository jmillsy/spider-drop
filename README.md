# Spider Drop - WiFi-Enabled Motion Detection System

An IoT spider drop system using ESP32-S2 with web-based control and configuration.

## Overview

The Spider Drop system combines PIR motion detection with a motorized mechanism controlled via a web interface. The system features configurable tick counting, comprehensive encoder statistics, and both automatic and manual trigger modes.

## Hardware Configuration

- **Board**: Adafruit Feather ESP32-S2
- **PIR Motion Sensor**: Pin 10 (digital input with pullup)
- **Motor Control**: Pin 5 (motor direction/enable)
- **Encoder**: Pin 6 (interrupt-driven quadrature counting)
- **Built-in LED**: Pin 13 (system status indicator)

## Features

### Core Functionality
- **Motion Detection**: PIR sensor triggers motorized drop mechanism
- **Precise Control**: Configurable tick counting with 10,000x precision scaling
- **Web Interface**: Mobile-friendly configuration and control panel
- **Manual Testing**: Web-based trigger button for testing without motion
- **Encoder Statistics**: Real-time monitoring of encoder performance and timing

### WiFi Connectivity
- **Station Mode**: Connects to configured WiFi network ("qj" network)
- **Access Point Mode**: Fallback AP "SpiderDrop-Config" (password: "spider123")
- **Automatic Switching**: Falls back to AP mode if station connection fails

### Web API Endpoints
- `GET /`: Main configuration web interface
- `GET /status`: JSON status including encoder stats and system info
- `POST /config`: Update tick configuration values
- `POST /trigger`: Manual trigger activation for testing

## Getting Started

### Prerequisites
- [PlatformIO Core](https://platformio.org/install/cli) or [PlatformIO IDE](https://platformio.org/platformio-ide)
- USB-C cable for programming
- WiFi network for remote access

### Building and Uploading

1. Connect ESP32-S2 via USB-C
2. Build and upload:
   ```bash
   pio run --target upload
   ```
3. Monitor serial output for WiFi connection:
   ```bash
   pio device monitor
   ```

### Configuration

#### Tick Values
The system uses a 10,000x scaling factor for precise control:
- **Real Ticks**: User-friendly values (e.g., 2.5 ticks)
- **Raw Ticks**: Internal encoder counts (e.g., 25,000 counts)
- **Valid Range**: 0.1 to 10.0 real ticks (1,000 to 100,000 raw counts)

#### WiFi Setup
WiFi settings are configured using compile-time parameters:

1. **Copy the configuration template:**
   ```bash
   cp private_config.template.ini private_config.ini
   ```

2. **Edit `private_config.ini` with your WiFi credentials:**
   ```ini
   [env:adafruit_feather_esp32s2]
   build_src_flags = 
       '-D WIFI_SSID_PARAM="your-wifi-network"'
       '-D WIFI_PASSWORD_PARAM="your-wifi-password"'
   ```

3. **Optional: Customize Access Point settings:**
   ```ini
   '-D AP_SSID_PARAM="CustomAP-Name"'
   '-D AP_PASSWORD_PARAM="custom-password"'
   ```

The `private_config.ini` file is gitignored and won't be committed to version control, keeping your credentials safe.

## Web Interface

### Accessing the Interface
1. Monitor serial output for IP address after boot
2. Connect phone/computer to same WiFi network
3. Navigate to displayed IP address in web browser
4. Use fallback AP "SpiderDrop-Config" if station mode fails

### Configuration Options
- **Up Ticks**: Motor movement in up direction
- **Down Ticks**: Motor movement in down direction  
- **Pause Ticks**: Delay between up and down movements
- **Manual Trigger**: Test button to simulate motion detection

## System Operation

### Motion Detection Cycle
1. PIR sensor detects motion
2. Motor moves up (configurable ticks)
3. System pauses (configurable ticks)
4. Motor moves down (configurable ticks)
5. System ready for next detection

### Encoder Monitoring
The system provides comprehensive encoder statistics:
- Total encoder transitions
- Average time between transitions
- Transition rate (transitions per second)
- Real-time tick conversion
- System uptime and status

## Libraries and Dependencies

```ini
# Web Server and WiFi
ESPAsyncWebServer
AsyncTCP
WiFi (built-in)

# JSON and Storage
ArduinoJson
Preferences (built-in)

# Core Libraries
Arduino Framework
```

## Project Structure

```
spider-drop/
├── platformio.ini          # Build configuration with web libraries
├── src/
│   └── main.cpp            # Complete IoT system implementation
├── lib/                    # Private libraries
├── include/                # Private headers
└── README.md              # This documentation
```

## API Reference

### Status Endpoint
`GET /status` returns system information:
```json
{
  "encoderCount": 12345,
  "encoderRate": 150.5,
  "uptime": 3600000,
  "upTicks": 2.5,
  "downTicks": 2.5,
  "pauseTicks": 1.0,
  "wifiSSID": "qj",
  "wifiRSSI": -45
}
```

### Configuration Endpoint
`POST /config` accepts JSON configuration:
```json
{
  "upTicks": 2.5,
  "downTicks": 2.5,
  "pauseTicks": 1.0
}
```

### Manual Trigger
`POST /trigger` activates the drop mechanism manually for testing.

## Troubleshooting

### WiFi Connection Issues
1. Check serial monitor for connection status
2. Verify WiFi credentials in code
3. Connect to "SpiderDrop-Config" AP if station mode fails
4. Check signal strength (RSSI) in status endpoint

### Encoder Issues
1. Monitor encoder statistics via web interface
2. Check encoder wiring and connections
3. Verify interrupt pin configuration (Pin 6)
4. Review encoder transition rates and timing

### Web Interface Access
1. Ensure device and phone on same WiFi network
2. Use IP address shown in serial monitor
3. Try fallback AP mode if station connection fails
4. Clear browser cache if interface doesn't update

## Configuration System

The project uses PlatformIO's private configuration system to separate code from sensitive data like WiFi credentials. This follows the convention described in [Arik Yavilevich's blog post](https://blog.yavilevich.com/2020/09/convention-for-compile-time-configuration-of-platformio-projects/).

### Configuration Files

- **`private_config.ini`**: Your personal settings (gitignored)
- **`private_config.template.ini`**: Template with examples
- **`include/config.h`**: Configuration parameters and defaults

### Configurable Parameters

All parameters are compile-time configurable via `private_config.ini`:

```ini
[env:adafruit_feather_esp32s2]
build_src_flags = 
    ; Required WiFi settings
    '-D WIFI_SSID_PARAM="your-network"'
    '-D WIFI_PASSWORD_PARAM="your-password"'
    
    ; Optional customizations
    '-D AP_SSID_PARAM="CustomAP"'
    '-D AP_PASSWORD_PARAM="custom-pass"'
    -D MOTOR_PWM_DUTY=180
    -D COOLDOWN_DURATION_MS=3000
    -D DEFAULT_FORWARD_TICKS=3.0
    -D DEFAULT_REVERSE_TICKS=2.0
```

## Technical Details

### Tick Conversion System
- Real ticks are user-friendly decimal values
- Raw ticks are internal encoder counts (10,000x multiplier)
- Conversion functions: `realToRaw()` and `rawToReal()`
- Configuration validation ensures values stay within safe ranges

### Motion Detection Logic
- PIR sensor uses digital input with internal pullup
- Rising edge triggers the drop sequence
- Manual trigger integrates seamlessly with motion detection
- Encoder provides precise position feedback

### Memory Usage
- Firmware size: ~739KB (51.2% of flash)
- RAM usage: ~50KB (15.5% of available RAM)
- Persistent storage via Preferences library

## Resources

- [ESP32-S2 Technical Reference](https://www.espressif.com/sites/default/files/documentation/esp32-s2_technical_reference_manual_en.pdf)
- [ESPAsyncWebServer Library](https://github.com/me-no-dev/ESPAsyncWebServer)
- [ArduinoJson Documentation](https://arduinojson.org/)
- [PlatformIO ESP32 Platform](https://docs.platformio.org/en/latest/platforms/espressif32.html)