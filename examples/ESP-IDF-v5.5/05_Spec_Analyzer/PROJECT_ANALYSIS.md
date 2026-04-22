# 05_Spec_Analyzer → Employee Assistant Project: Migration Analysis

## Executive Summary
**Current:** Real-time audio FFT spectrum analyzer  
**Target:** Voice-enabled employee assistant with AWS backend integration  
**Status:** 85% of hardware/software stack is directly reusable

---

## 1. CURRENT ARCHITECTURE & CAPABILITIES

### Hardware Foundation ✓ READY
- **ESP32-S3:** 240MHz dual-core CPU, 8MB PSRAM, WiFi/BLE
- **Display:** 1.75" AMOLED touch display (300×170px, CST9217 touch IC)
- **Audio:** ES8311 codec with dual microphones + speaker
- **Power:** USB-C, battery-ready design
- **Connectivity:** WiFi 802.11b/g/n, Bluetooth 5.0, SPI/I2C/I2S buses

### Software Stack Status

| Component | Current | Reusable? | Notes |
|-----------|---------|-----------|-------|
| **LVGL 9.x** | ✓ Active | ✓✓ YES | Use for UI flows, widget library, touch input |
| **FreeRTOS** | ✓ Kernel | ✓✓ YES | Task scheduling, real-time processing |
| **ESP-IDF 5.5** | ✓ Framework | ✓✓ YES | WiFi, security, NVS storage |
| **Audio I/O (ESP-DSP)** | ✓ FFT only | ⚠️ PARTIAL | Keep I2S, need VAD, keyword detection |
| **ESP-LV Adapter** | ✓ Active | ✓✓ YES | Display driver, thread-safe rendering |
| **Networking** | ✗ Disabled | ⚠️ TODO | Must enable WiFi stack, add MQTT/HTTPS |
| **Audio Codec** | ✓ ES8311 | ✓✓ YES | Microphone input ready, speaker output ready |

---

## 2. REQUIRED MODIFICATIONS BY FEATURE

### 2.1 BASIC UI FLOWS - Employee Assistant Interface

#### Current State
- Single-purpose spectrum display canvas
- No navigation, no menus, no state management
- Timer-driven rendering (33ms refresh)

#### Modifications Needed

**A. UI Architecture Refactoring**

```
Current:                          Target:
main.c (monolithic)       →       main.c (init only)
└─ app_main()                     ├─ ui_screens/
   ├─ display init                │  ├─ home_screen.c (dashboard)
   ├─ LVGL timer                  │  ├─ voice_command_screen.c
   ├─ FFT task                    │  ├─ assistant_menu.c
   └─ no state                    │  ├─ settings_screen.c
                                  │  └─ wifi_setup_screen.c
                                  ├─ ui_manager.c (screen routing)
                                  ├─ assistant_state.c (context)
                                  └─ notification_overlay.c
```

**B. Required Components to Add**

1. **Screen Management System**
   ```c
   // ui_screens.h
   typedef enum {
       SCREEN_HOME,           // Dashboard with quick actions
       SCREEN_LISTENING,      // Voice input active indicator
       SCREEN_PROCESSING,     // AWS API call in progress
       SCREEN_RESULT,         // Display assistant response
       SCREEN_MENU,           // Quick actions menu
       SCREEN_SETTINGS,       // WiFi, volume, profile
       SCREEN_ERROR,          // Network/API error handling
   } assistant_screen_t;
   
   typedef struct {
       lv_obj_t *screen;
       void (*on_enter)(void *ctx);
       void (*on_exit)(void *ctx);
       void (*on_touch)(int16_t x, int16_t y);
   } screen_handler_t;
   ```

2. **Home Screen (Dashboard)**
   - Profile avatar/name display
   - Time/date widget
   - Connection status indicator (WiFi, AWS)
   - 3-4 quick action buttons:
     * "Send Message" → composing task
     * "Check Schedule" → calendar integration
     * "Create Reminder" → voice-to-reminder
     * "Call Manager" → direct communication
   - Audio waveform animation during listening
   - Last action timestamp

3. **Voice Command Screen**
   - Large microphone icon with pulsing animation
   - "Listening..." text
   - Real-time audio level meter (use FFT output)
   - Cancel button (X)
   - Timeout countdown timer

4. **Result Display Screen**
   - Recognized command text (confidence score)
   - Assistant response/action summary
   - Success/failure indicator
   - "Retry" / "Dismiss" buttons
   - Auto-advance to home after 3 seconds

5. **Settings/WiFi Configuration Screen**
   - WiFi network list (scannable)
   - WiFi password input
   - AWS endpoint configuration
   - Microphone gain adjustment (0-24dB visual slider)
   - Volume control
   - Employee profile setup (name, ID, department)

**C. UI Implementation Strategy**
- **Keep:** LVGL canvas for waveform/spectrum display (reuse timer callback)
- **Use LVGL Widgets:**
  * `lv_button` - Quick action buttons
  * `lv_label` - Text responses
  * `lv_arc` - Volume/level indicators
  * `lv_slider` - Settings adjustment
  * `lv_textarea` - WiFi password input
  * `lv_image` - Status icons
- **Animation:** Lottie animations or frame-based for listening pulse
- **Theme:** Material Design Dark theme (battery-friendly AMOLED)

**D. State Management**
```c
typedef struct {
    assistant_screen_t current_screen;
    const char *employee_id;
    const char *device_name;
    bool wifi_connected;
    bool aws_connected;
    const char *last_command;
    const char *last_response;
    uint32_t battery_level;
    int8_t mic_gain;
    int8_t speaker_volume;
} assistant_state_t;
```

---

### 2.2 AWS CONNECTIVITY - Cloud Integration

#### Current State
- WiFi disabled in sdkconfig
- No MQTT/HTTPS libraries
- No cloud credentials/certificates

#### Modifications Needed

**A. WiFi Stack Setup**

1. **Enable WiFi in sdkconfig**
   ```ini
   CONFIG_ESP_WIFI_AUTH_WEP=y
   CONFIG_ESP32_DEFAULT_CPU_FREQ_240=y
   CONFIG_SPIRAM_MODE_OCT=y
   CONFIG_LWIP_IPV4=y
   CONFIG_LWIP_IPV6=n
   ```

2. **Add WiFi Connection Manager**
   ```c
   // components/wifi_manager/
   esp_err_t wifi_manager_init(void);
   esp_err_t wifi_manager_connect(const char *ssid, const char *password);
   esp_err_t wifi_manager_scan_networks(void);
   bool wifi_manager_is_connected(void);
   void wifi_manager_set_callback(wifi_event_cb_t cb);
   ```

**B. AWS Connectivity Options** (Choose 1-2)

**Option 1: AWS IoT Core MQTT** (Recommended for real-time)
- Pub/Sub for command/response messaging
- Device certificates + private key storage (NVS flash)
- Connection pooling with automatic reconnect

**Option 2: AWS Lambda via HTTPS** (Simpler, stateless)
- Direct REST API calls to Lambda functions
- Request signing with AWS Signature v4
- Suitable for discrete tasks

**Option 3: Amazon Polly/Lex (Hybrid)**
- Lex for intent recognition (voice input → intent)
- Polly for text-to-speech responses
- Session management

**Recommended Implementation: MQTT + Lambda Hybrid**
```
Device  ──MQTT──>  IoT Core  ──Trigger──>  Lambda (Processor)
  ↑                                            │
  └────MQTT (Response)────────────────────────┘
```

**C. AWS Library Integration**

1. **Add esp-aws-iot Component**
   ```yaml
   # main/idf_component.yml
   dependencies:
     espressif/esp-aws-iot:
       version: "^1.0"
       public: true
     espressif/esp-tls:
       version: "*"
   ```

2. **Certificate Management**
   ```c
   // components/aws_manager/aws_config.c
   #include "aws_iot_config.h"
   
   static const uint8_t aws_root_ca_pem[] = {
       // AWS Root CA certificate (PEM embedded)
   };
   static const uint8_t device_certificate_pem[] = {
       // Device certificate
   };
   static const uint8_t device_private_key_pem[] = {
       // Private key
   };
   
   // Store in NVS for persistence:
   nvs_set_blob(nvs_handle, "aws_cert", device_certificate_pem, cert_len);
   ```

3. **MQTT Connection Handler**
   ```c
   // components/aws_manager/
   esp_err_t aws_iot_init(const aws_config_t *config);
   esp_err_t aws_iot_connect(void);
   esp_err_t aws_iot_publish_command(const cJSON *command);
   void aws_iot_set_message_callback(mqtt_event_callback_t cb);
   bool aws_iot_is_connected(void);
   ```

4. **Payload Structure**
   ```json
   // Device → AWS (Voice Command)
   {
     "device_id": "esp32-s3-001",
     "employee_id": "EMP12345",
     "timestamp": 1705123456,
     "command_type": "voice_intent",
     "recognized_text": "send email to john",
     "confidence": 0.95,
     "audio_duration_ms": 1850
   }
   
   // AWS → Device (Response)
   {
     "request_id": "req-12345",
     "action": "send_email",
     "action_data": {
       "recipient": "john@company.com",
       "subject": "Quick message",
       "body": "User initiated via voice"
     },
     "response_text": "Email ready to send to John",
     "response_audio_url": "s3://bucket/audio-response.mp3"
   }
   ```

**D. AWS Lambda Function Skeleton**
```python
# AWS Lambda (Python 3.11) - Handler for commands
import json
import boto3
from datetime import datetime

def lambda_handler(event, context):
    """Process voice commands from employee assistant device"""
    
    device_id = event.get('device_id')
    employee_id = event.get('employee_id')
    command_text = event.get('recognized_text')
    
    # Route to action handlers
    if 'email' in command_text.lower():
        action = handle_email_intent(employee_id, command_text)
    elif 'schedule' in command_text.lower():
        action = handle_calendar_intent(employee_id)
    elif 'reminder' in command_text.lower():
        action = handle_reminder_intent(employee_id, command_text)
    elif 'message' in command_text.lower():
        action = handle_messaging_intent(employee_id, command_text)
    else:
        action = {'type': 'error', 'text': 'Command not recognized'}
    
    # Generate audio response via Polly
    response_audio = synthesize_speech(action.get('response_text'))
    
    return {
        'statusCode': 200,
        'body': json.dumps({
            'request_id': context.request_id,
            'action': action,
            'response_audio_url': response_audio
        })
    }
```

**E. Network Error Handling**
- Automatic reconnect with exponential backoff
- Message queue for offline operations
- Periodic WiFi health check
- Display connection status on UI (icon + toast notifications)

---

### 2.3 KEYWORD VOICE RECOGNITION - On-Device & Cloud

#### Current State
- Raw audio capture with FFT analysis
- No keyword detection
- No speech-to-text processing
- No wake word

#### Modifications Needed

**A. Wake Word Detection (On-Device)**

**Approach 1: TinyML - Lightweight Wake Word Engine (Recommended)**
- Pre-trained CNN/RNN on "Hey Assistant" or custom wake word
- ~2-5MB model, <100ms latency on ESP32-S3
- Library: `tflite-micro` component

**Approach 2: Simple Keyword Spotting**
- Frequency domain matching (MFCC features)
- Shorter wake words only ("Assistant", "Help", "Alex")
- ~50KB model

**Approach 3: Cloud-based (No local detection)**
- Send continuous short audio chunks to AWS
- Lambda performs keyword detection
- Higher latency, higher power

**Recommended: Hybrid Approach**
```
1. Local wake word detection (TinyML) - low power
   ↓ (if triggered)
2. Start recording full command audio
   ↓
3. Send to AWS Lex/Speech-to-Text
   ↓
4. Get intent + entity extraction
   ↓
5. Route to appropriate Lambda handler
```

**B. Implementation: Wake Word Engine**

1. **Add TensorFlow Lite Component**
   ```yaml
   # main/idf_component.yml
   dependencies:
     espressif/tflite-micro:
       version: "^1.0"
   ```

2. **Wake Word Model** (Pre-trained or custom)
   ```
   // Use Google's trained "Hey Google" model or train custom:
   // https://github.com/ARM-software/ML-KWS-for-MCU
   
   // embedded_model.h
   static const uint8_t wake_word_model[] = {
       0x1c, 0x00, 0x00, 0x00, 0x54, 0x46, 0x4c, 0x33,  // TFLite magic
       // ... model binary (1-3MB)
   };
   ```

3. **Wake Word Detection Task**
   ```c
   // components/voice_processor/wake_word_detector.c
   
   #define WAKE_WORD_CONFIDENCE_THRESHOLD 0.7
   #define AUDIO_CHUNK_MS 160  // Process 160ms chunks
   
   void wake_word_detection_task(void *pvParameters)
   {
       tflite_interpreter_t *interpreter = NULL;
       TfLiteTensor *input_tensor = NULL;
       
       // Initialize model
       const tflite_model_t *model = tflite_model_init(wake_word_model);
       interpreter = tflite_interpreter_new(model, NULL);
       input_tensor = interpreter->inputs[0];
       
       // Circular buffer for rolling audio
       float audio_window[AUDIO_CHUNK_SAMPLES];
       
       while (1) {
           // Read audio chunk (160ms @ 16kHz = 2560 samples)
           bsp_extra_i2s_read(audio_window, AUDIO_CHUNK_BYTES, &bytes_read, portMAX_DELAY);
           
           // Skip if not listening or already in command mode
           if (!assistant_state.listening_for_wake_word) {
               vTaskDelay(pdMS_TO_TICKS(100));
               continue;
           }
           
           // Extract MFCC or raw features
           float *features = extract_audio_features(audio_window);
           
           // Run inference
           memcpy(input_tensor->data.f, features, input_tensor->bytes);
           tflite_interpreter_invoke(interpreter);
           
           // Get output
           TfLiteTensor *output = interpreter->outputs[0];
           float *confidence = output->data.f;  // [bg, wake_word]
           
           if (confidence[1] > WAKE_WORD_CONFIDENCE_THRESHOLD) {
               ESP_LOGI(TAG, "Wake word detected! Confidence: %.2f", confidence[1]);
               
               // Signal main app
               xQueueSend(event_queue, &(event_t){
                   .type = EVENT_WAKE_WORD_DETECTED,
                   .data = {.confidence = confidence[1]}
               }, 0);
               
               assistant_state.listening_for_wake_word = false;  // Prevent re-trigger
               vTaskDelay(pdMS_TO_TICKS(1000));  // Debounce
           }
           
           vTaskDelay(pdMS_TO_TICKS(AUDIO_CHUNK_MS / 2));  // 50% overlap
       }
   }
   ```

**C. Speech-to-Text Pipeline**

**Option A: Amazon Transcribe (Cloud)**
- Highest accuracy
- Supports speaker identification
- Session-based API
- Cost: ~$0.02-0.04 per audio minute

**Option B: AWS Lex (Cloud)**
- Built-in NLU (intent + entity extraction)
- No separate wake word needed (just send audio)
- Direct intent routing
- Cost: ~$0.00075 per request

**Option C: Local STT** (Experimental)
- Open-source `tiny-speech-recognizer` (high error rate)
- Not practical for robust employee assistant

**Recommended: AWS Lex for Direct Intent Recognition**

```c
// components/voice_processor/lex_processor.c

typedef struct {
    char recognized_text[512];
    char intent[64];
    char slot_1_key[32];
    char slot_1_value[128];
    float confidence;
} lex_response_t;

esp_err_t lex_process_audio(const void *audio_buffer, size_t audio_len, 
                             lex_response_t *out_response)
{
    // 1. Encode audio as uLaw or OPUS
    void *encoded_audio = audio_encoder_encode(audio_buffer, audio_len);
    
    // 2. Send to AWS Lex via HTTPS
    const char *lex_request = cJSON_PrintUnformatted(request_json);
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_url(client, "https://models.lex.region.amazonaws.com/...");
    esp_http_client_set_method(client, HTTP_METHOD_POST);
    esp_http_client_set_header(client, "Content-Type", "audio/mpeg");
    esp_http_client_set_post_field(client, (const char *)encoded_audio, encoded_len);
    
    // 3. Parse JSON response
    int status_code = esp_http_client_perform(client);
    if (status_code == 200) {
        cJSON *response = cJSON_Parse(response_buffer);
        
        // Extract intent, slots, confidence
        const char *intent = cJSON_GetObjectItem(response, "sessionState")
            ->child->string;  // e.g., "SendEmail"
        
        memcpy(out_response->intent, intent, sizeof(out_response->intent));
        // ... parse slots
        
        cJSON_Delete(response);
        return ESP_OK;
    }
    
    esp_http_client_cleanup(client);
    return ESP_FAIL;
}
```

**D. Voice Command Flow Integration**

```
[User Speaks]
    ↓
┌─────────────────────────────────────────┐
│ 1. Wake Word Detection (TFLite - Local) │  ~100ms latency
│    └─> if not triggered → sleep        │
└─────────────────────────────────────────┘
    ↓ [Wake word detected]
┌─────────────────────────────────────────┐
│ 2. Record Full Audio                    │  Duration: user decides
│    (Show pulsing "Listening" UI)        │
│    └─> 30 second max timeout            │
└─────────────────────────────────────────┘
    ↓ [User stops or timeout]
┌─────────────────────────────────────────┐
│ 3. Audio Compression (OPUS/μLaw)        │  ~200ms
│    └─> Reduce from 480KB to 30KB (1s)  │
└─────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────┐
│ 4. Send to AWS Lex                      │  ~800-1500ms network
│    └─> Intent classification + slots   │
└─────────────────────────────────────────┘
    ↓ [Get Intent: "SendEmail"]
┌─────────────────────────────────────────┐
│ 5. Route to Lambda Handler               │  ~300-500ms processing
│    └─> Execute business logic           │
└─────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────┐
│ 6. Generate Response Audio (Polly)      │  ~500-1000ms
│    └─> TTS + download MP3               │
└─────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────┐
│ 7. Play Audio + Show Result Screen      │  Real-time
│    └─> "Email to John ready to send"   │
└─────────────────────────────────────────┘

Total E2E Latency: ~2.5-3.5 seconds (acceptable for voice assistant)
```

**E. Keyword Detection Configuration**

```c
// components/voice_processor/voice_config.h

#define WAKE_WORD "hey assistant"
#define WAKE_WORD_CONFIDENCE_THRESHOLD 0.75
#define COMMAND_TIMEOUT_SEC 10
#define COMMAND_MIN_DURATION_MS 500
#define COMMAND_MAX_DURATION_MS 30000
#define AUDIO_SAMPLE_RATE 16000
#define AUDIO_BITWIDTH 16

// Supported intents (matched by Lex)
typedef enum {
    INTENT_SEND_EMAIL,
    INTENT_CREATE_REMINDER,
    INTENT_CHECK_CALENDAR,
    INTENT_CALL_MANAGER,
    INTENT_SEND_MESSAGE,
    INTENT_SET_STATUS,
    INTENT_UNKNOWN,
} lex_intent_t;
```

---

## 3. PROJECT STRUCTURE AFTER MODIFICATIONS

```
05_Spec_Analyzer/
├── main/
│   ├── main.c                          [MODIFY: Refactor to init + task creation]
│   ├── idf_component.yml               [ADD: AWS IoT, TFLite dependencies]
│   └── Kconfig                         [NEW]
│
├── components/
│   ├── bsp_extra/                      [KEEP: Audio codec wrapper]
│   │   └── src/bsp_board_extra.c      [MODIFY: Add speaker output for Polly]
│   │
│   ├── ui_manager/                     [NEW: Screen routing & state]
│   │   ├── include/ui_manager.h
│   │   ├── ui_screens.h
│   │   ├── assistant_state.h
│   │   └── src/
│   │       ├── ui_manager.c
│   │       ├── home_screen.c
│   │       ├── voice_command_screen.c
│   │       ├── result_screen.c
│   │       └── settings_screen.c
│   │
│   ├── voice_processor/                [NEW: Wake word + command recognition]
│   │   ├── include/
│   │   │   ├── voice_processor.h
│   │   │   ├── wake_word_detector.h
│   │   │   ├── lex_processor.h
│   │   │   └── voice_config.h
│   │   ├── models/
│   │   │   └── wake_word_model.h      [Embedded TFLite model]
│   │   └── src/
│   │       ├── wake_word_detector.c
│   │       ├── audio_features.c       [MFCC extraction]
│   │       ├── lex_processor.c
│   │       └── voice_processor.c
│   │
│   ├── wifi_manager/                   [NEW: WiFi provisioning & management]
│   │   ├── include/wifi_manager.h
│   │   └── src/
│   │       ├── wifi_manager.c
│   │       ├── wifi_provisioning.c    [BLE + SoftAP provisioning]
│   │       └── wifi_events.c
│   │
│   ├── aws_manager/                    [NEW: MQTT + Lambda integration]
│   │   ├── include/
│   │   │   ├── aws_config.h
│   │   │   └── aws_iot_handler.h
│   │   ├── certs/
│   │   │   ├── AmazonRootCA1.pem
│   │   │   ├── device_cert.pem.crt
│   │   │   └── private.pem.key
│   │   └── src/
│   │       ├── aws_iot_handler.c
│   │       ├── mqtt_connection.c
│   │       ├── aws_payload.c          [JSON serialization]
│   │       └── certificate_storage.c  [NVS persistence]
│   │
│   ├── audio_output/                   [NEW: Polly response playback]
│   │   ├── include/audio_output.h
│   │   └── src/
│   │       ├── audio_output.c
│   │       ├── mp3_decoder.c           [Using esp-libhelix-mp3]
│   │       └── http_audio_stream.c
│   │
│   ├── storage_manager/                [NEW: NVS for config, credentials]
│   │   ├── include/storage_manager.h
│   │   └── src/storage_manager.c
│   │
│   └── utils/                          [NEW: Shared utilities]
│       ├── event_queue.h
│       ├── json_utils.h
│       └── http_client_wrapper.h
│
├── CMakeLists.txt                      [MODIFY: Add new components]
├── sdkconfig.defaults                  [MODIFY: Enable WiFi, TLS, update DSP settings]
├── partitions.csv                      [MODIFY: Add storage partition for models/certs]
│
├── .aws/                               [NEW: AWS configuration]
│   ├── config                          [AWS region, endpoints]
│   └── credentials                     [API keys for provisioning]
│
├── aws_lambda/                         [NEW: Reference Lambda functions]
│   ├── process_voice_command.py
│   ├── send_email_handler.py
│   ├── calendar_handler.py
│   └── requirements.txt
│
└── docs/
    ├── ARCHITECTURE.md                 [System design overview]
    ├── API_INTEGRATION.md              [AWS endpoints & payloads]
    ├── VOICE_FLOW.md                   [Command processing pipeline]
    ├── SETUP_GUIDE.md                  [WiFi provisioning, AWS certs]
    ├── DEPLOYMENT.md                   [Flash, build, release]
    └── TROUBLESHOOTING.md              [Common issues]
```

---

## 4. DEPENDENCY ADDITIONS SUMMARY

### New Components to Add (via ESP-IDF/managed_components)

```yaml
# main/idf_component.yml
dependencies:
  # Already present:
  lvgl/lvgl: "^9.*"
  espressif/esp-dsp: '*'
  
  # NEW - AWS Integration:
  espressif/esp-aws-iot: "^1.0"                    # MQTT + IoT Core
  espressif/esp-tls: "*"                          # TLS/SSL for HTTPS
  espressif/esp-http-client: "*"                  # HTTP client for Lex/Polly
  
  # NEW - Voice Recognition:
  espressif/tflite-micro: "^1.0"                  # TensorFlow Lite for wake word
  
  # Already present but need config:
  espressif/esp-audio-player: "*"                 # For Polly response playback
  chmorgan/esp-libhelix-mp3: "*"                  # MP3 decoder for Polly
  
  # NEW - WiFi Provisioning:
  espressif/wifi_provisioning: "*"                # BLE + SoftAP provisioning
  
  # Already present - just reuse:
  espressif/esp-codec-dev: "*"
  espressif/esp_lcd_touch: "*"
```

### Updated sdkconfig Settings

```ini
# Networking
CONFIG_ESP_WIFI_ENABLED=y
CONFIG_ESP_WIFI_STATION_MODE=y
CONFIG_LWIP_IPV4=y
CONFIG_LWIP_DNS=y

# Security/TLS
CONFIG_MBEDTLS_ENABLED=y
CONFIG_MBEDTLS_AES_C=y
CONFIG_MBEDTLS_ECP_C=y
CONFIG_MBEDTLS_SHA256_C=y

# Memory
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_SPIRAM_OCCUPY_EXTERNAL_BANKSIZE=0
CONFIG_HEAP_MEMORY_PROTECTION=y

# PSRAM for audio buffering
CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=4096

# FreeRTOS
CONFIG_FREERTOS_TASK_NOTIFICATION=y
CONFIG_FREERTOS_USE_TRACE_FACILITY=y

# NVS for credential storage
CONFIG_NVS_ENCRYPTION=y
```

### Partition Table Updates

```csv
# Current layout
nvs,        data, nvs,     0x9000,   0x6000
otadata,    data, ota,    0xf000,   0x2000
ota_0,      app,  ota_0,  0x11000,  0x200000
ota_1,      app,  ota_1, 0x211000,  0x200000
...

# New layout with room for TFLite model + certificates
nvs,        data, nvs,      0x9000,    0x6000
storage,    data, spiffs,  0xf000,   0x100000    [NEW: 1MB for models/certs]
otadata,    data, ota,   0x10f000,    0x2000
ota_0,      app,  ota_0, 0x111000,  0x1e0000
ota_1,      app,  ota_1, 0x2f1000,  0x1e0000
factory,    app,  factory, ...        ...        [OTA fallback]
```

---

## 5. DEVELOPMENT PHASES & EFFORT ESTIMATE

### Phase 1: UI Framework & Screens (2-3 weeks)
- [ ] Refactor main.c to modular structure
- [ ] Implement screen manager + routing
- [ ] Build home dashboard UI
- [ ] Add voice command listening screen
- [ ] Create result display + notification system
- [ ] **Effort:** 80-120 hours (experienced: 40-60 hrs)

### Phase 2: WiFi & Cloud Connectivity (2-3 weeks)
- [ ] Enable WiFi stack in sdkconfig
- [ ] Implement WiFi provisioning (BLE + SoftAP)
- [ ] Build WiFi connection manager
- [ ] Integrate AWS IoT Core MQTT
- [ ] Add certificate management to NVS
- [ ] Implement message queue for offline resilience
- [ ] **Effort:** 60-100 hours

### Phase 3: Voice Recognition & Processing (3-4 weeks)
- [ ] Integrate TensorFlow Lite for wake word
- [ ] Create/train wake word model or use pre-trained
- [ ] Build audio feature extraction (MFCC)
- [ ] Implement AWS Lex integration via HTTPS
- [ ] Add audio compression (μLaw or Opus)
- [ ] Build voice command state machine
- [ ] **Effort:** 100-150 hours

### Phase 4: Audio Output & Assistant Responses (1-2 weeks)
- [ ] Integrate Amazon Polly TTS service
- [ ] Add MP3 streaming & decoding
- [ ] Implement response audio playback
- [ ] Add notification sounds
- [ ] **Effort:** 30-50 hours

### Phase 5: Backend Services & Testing (2-3 weeks)
- [ ] Create Lambda handlers for each intent
- [ ] Set up DynamoDB for command history
- [ ] Integrate with corporate APIs (email, calendar, messaging)
- [ ] End-to-end testing (offline + online)
- [ ] Load testing & latency optimization
- [ ] **Effort:** 70-100 hours

### Phase 6: Optimization & Deployment (1-2 weeks)
- [ ] Power profiling & optimization
- [ ] Security audit (credentials, TLS, auth)
- [ ] OTA update mechanism
- [ ] Documentation & training
- [ ] **Effort:** 40-60 hours

**Total Estimated Effort: 380-560 hours (9.5-14 weeks for 1 developer)**  
**Team Effort (3 developers): 3-5 weeks**

---

## 6. TECHNICAL RISKS & MITIGATION

| Risk | Impact | Mitigation |
|------|--------|-----------|
| **WiFi connectivity intermittent** | Voice commands fail | Implement auto-reconnect, message queue, offline mode UI |
| **Wake word false positives** | Battery drain, user annoyance | Use high threshold (>0.75), test with background noise |
| **AWS Lex timeout (>2s)** | Poor user experience | Add loading screen, timeout fallback to local commands, retry logic |
| **Certificate expiration** | Device can't connect | Implement cert update over OTA, pre-expiration alerts |
| **PSRAM insufficient** | Crashes during audio processing | Monitor heap fragmentation, use SPIRAM pools, profile memory |
| **MP3 decoding latency** | Delayed Polly responses | Pre-allocate decoder, use streaming vs. full buffering |
| **Lex cost overrun** | Budget exceeded | Set request quotas in Lambda, implement caching for repeated queries |

---

## 7. REFERENCE IMPLEMENTATIONS

### Similar Projects to Review
1. **ESP-Brookesia AI Buddy** (`../03_esp-brookesia/`)
   - Advanced audio processing, WiFi integration, AI backend
   - Reference for LVGL UI patterns + voice integration
   
2. **ESP32-Lyra Project** (Open-source)
   - Wake word detection pipeline
   - Audio codec management
   
3. **Amazon Alexa SDK for C** (Proprietary)
   - Full end-to-end voice assistant
   - Use patterns for cloud integration

### AWS Services Needed
- **AWS IoT Core** - MQTT broker
- **AWS Lambda** - Serverless processors
- **AWS Lex** - NLU intent recognition
- **Amazon Polly** - Text-to-speech
- **AWS S3** - Audio file storage
- **Amazon Cognito** - Device authentication
- **Amazon DynamoDB** - Command history DB

---

## 8. QUICK START CHECKLIST

### Pre-Implementation
- [ ] Request AWS account + permissions (IoT Core, Lex, Polly, Lambda)
- [ ] Generate device certificates (AWS IoT Core)
- [ ] Select wake word + obtain/train TFLite model
- [ ] Define intent schema (Lex) matching your employee workflows
- [ ] Plan Lambda handlers for each intent

### Build Setup
- [ ] Update main/idf_component.yml with new dependencies
- [ ] Update sdkconfig for WiFi + TLS
- [ ] Create partition table with storage partition
- [ ] Create aws_manager component skeleton

### Development Order
1. Get WiFi provisioning working
2. Get AWS MQTT connection working
3. Build basic UI screens (no voice yet)
4. Add wake word detection (local, no network)
5. Integrate Lex for intent recognition
6. Add Polly response playback
7. End-to-end testing

---

## 9. RESOURCE ESTIMATES

| Component | ROM (KB) | RAM (KB) | Notes |
|-----------|----------|----------|-------|
| Current firmware | 580 | 150 (stack) | Spec analyzer only |
| WiFi stack | +200 | +50 | Driver + IP stack |
| AWS IoT MQTT | +150 | +80 | Connection + TLS |
| TFLite (lite) | +300 | +40 (inference) | Model separate |
| Wake word model | — | +500 | Stored in flash, loaded on demand |
| LVGL screens | +100 | +60 | Widget library |
| **TOTAL** | ~1330 | ~230 (avg) | **Within ESP32-S3 16MB flash + 8MB PSRAM** ✓ |

---

## Conclusion

The 05_Spec_Analyzer project has **excellent hardware and software foundation** for transforming into an Employee Assistant. The ESP32-S3 board's audio processing, display, and WiFi capabilities are perfectly suited. The main work is:

1. **Architectural refactoring** (UI framework + state management)
2. **AWS integration** (MQTT + Lambda routing)
3. **Voice intelligence** (wake word detection + intent recognition)

With proper planning and phased development, this can be production-ready in **3-5 months** with a small dedicated team.

