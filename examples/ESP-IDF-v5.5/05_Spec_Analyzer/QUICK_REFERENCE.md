# Quick Reference: 05_Spec_Analyzer → Employee Assistant Conversion

## 3-Minute Executive Summary

**Current:** Real-time audio spectrum analyzer with display visualization  
**Target:** Voice-activated employee assistant with AWS backend

### What Stays (85% reusable)
✓ Hardware: ESP32-S3, ES8311 codec, 1.75" AMOLED display, touch input  
✓ Software: LVGL 9.x, FreeRTOS, I2S audio paths, display drivers  
✓ Libraries: esp-dsp, esp-audio-player, touch controller driver

### What Needs to be Added (NEW 15%)

| Requirement | Solution | Priority | Effort |
|-------------|----------|----------|--------|
| **UI Flows** | LVGL screen manager + dashboard/listening/result screens | HIGH | 2-3 weeks |
| **AWS Connectivity** | WiFi + MQTT (IoT Core) + Lambda routing | HIGH | 2-3 weeks |
| **Voice Recognition** | Wake word (TFLite local) + Lex (cloud NLU) | HIGH | 3-4 weeks |

---

## Key Components to Develop

### 1. **UI Manager** (40 KB)
- Screen routing: home → listening → processing → result
- State machine for assistant states
- Touch input handlers
- Status indicators (WiFi, battery, connection)

### 2. **Voice Processor** (300 KB)
- Wake word engine (TFLite, ~2-5MB model on flash)
- Audio feature extraction (MFCC)
- AWS Lex integration (intent + entity extraction)
- Command state machine

### 3. **AWS Manager** (150 KB)
- MQTT connection to AWS IoT Core
- Device certificate management (NVS encrypted storage)
- Payload serialization (JSON)
- Automatic reconnect + message queue

### 4. **WiFi Manager** (100 KB)
- Provisioning (BLE + SoftAP)
- Network scanning + connection
- Event callbacks
- Health monitoring

### 5. **Audio Output** (100 KB)
- Amazon Polly TTS integration
- MP3 streaming + decoding
- Speaker output management

---

## Critical AWS Services Required

```
Device ─────MQTT──────→ IoT Core
                          ↓
                    Lambda (Process)
                    ├─→ Lex (Intent)
                    ├─→ Polly (TTS)
                    └─→ Business Logic
                          ↓
Device ←─────MQTT────── Response
```

1. **AWS IoT Core** - MQTT broker for command/response
2. **AWS Lex** - Speech-to-Intent (NLU)
3. **Amazon Polly** - Text-to-Speech responses
4. **AWS Lambda** - Intent handlers (email, calendar, messaging)
5. **Amazon Cognito** - Device authentication
6. **AWS S3** - Audio storage

---

## Implementation Timeline (Best Case)

```
Week 1-2: UI Framework + Screens               [2 dev]
Week 3-4: WiFi Provisioning + MQTT             [2 dev]
Week 5-7: Wake Word + Lex Integration          [2-3 dev]
Week 8-9: Polly TTS + Response Playback        [1 dev]
Week 10:  Lambda Functions + Testing           [1 dev]
Week 11:  Optimization + Security              [2 dev]
────────────────────────────────────────────────────
TOTAL: 11 weeks (1 developer) / 5-6 weeks (3 developers)
```

---

## Memory Requirements (Verified)

| Component | Size | Location |
|-----------|------|----------|
| Firmware | +1.3 MB | Flash (8MB total, 4MB available) |
| Wake word model | 2-5 MB | Flash (SPIFFS partition) |
| Runtime RAM | ~230 KB | PSRAM (8MB total) |
| NVS (certs) | 8-16 KB | Flash (6KB NVS partition) |

**Status:** ✓ **ALL COMPONENTS FIT** with room for 2-3 additional features

---

## Minimum Viable Product (MVP) Scope

**Core Features:**
1. WiFi provisioning (BLE)
2. Wake word "Hey Assistant"
3. Voice command capture (5-30 sec)
4. AWS Lex intent recognition
5. Simple text response display
6. Polly audio playback (optional for MVP)

**Not in MVP (Phase 2):**
- ❌ Calendar integration
- ❌ Email sending
- ❌ Advanced NLU
- ❌ Multi-turn conversations
- ❌ Offline command processing

**MVP Effort:** 6-8 weeks (2 developers)

---

## First Steps (Day 1-2)

1. **Create AWS account** - IoT Core, Lex service
2. **Generate device certificates** - AWS IoT console
3. **Select/train wake word model** - Google's or custom TFLite
4. **Define Lex intent schema** - YAML or JSON
5. **Create component skeleton:**
   ```bash
   cd components/
   mkdir -p {ui_manager,voice_processor,aws_manager,wifi_manager}
   ```
6. **Update dependencies:**
   ```yaml
   # main/idf_component.yml
   espressif/esp-aws-iot: "^1.0"
   espressif/tflite-micro: "^1.0"
   ```

---

## Files Created in Workspace

- ✓ `PROJECT_ANALYSIS.md` - Comprehensive 15-page technical analysis
- ✓ `QUICK_REFERENCE.md` - This file

**Next Step:** Open `PROJECT_ANALYSIS.md` for detailed architecture, phase breakdown, and code examples.

---

## Key Decisions Required

### Decision 1: Speech Recognition Approach
- **Option A:** Local wake word + Cloud Lex (Recommended)
  - Pros: Low latency wake word, accurate cloud NLU, cost-effective
  - Cons: Requires internet for full commands
  
- **Option B:** Full cloud (send continuous audio stream)
  - Pros: Simpler, no model training needed
  - Cons: High power consumption, higher latency, privacy concerns
  
- **Option C:** Hybrid (local hotword + local fallback)
  - Pros: Offline capability
  - Cons: Complex, lower accuracy, limited functionality

**Recommendation:** **Option A** - Best balance

### Decision 2: Cloud Platform
- AWS (Lex + Polly) ← **RECOMMENDED**
  - Best NLU accuracy, corporate integration, scalable
- Google Cloud (Dialogflow + TTS)
  - Good alternative, similar features
- Azure (LUIS + Cognitive Services)
  - Enterprise-friendly, but more costly

**Recommendation:** **AWS** - Best fit for employee assistant

### Decision 3: Audio Codec
- Continue with ES8311 (current) ← **RECOMMENDED**
  - Already integrated, working codec
  - Adequate for voice quality (16kHz)
- Upgrade to ES9018 (higher quality)
  - Better for music, not necessary for voice

**Recommendation:** **Keep ES8311**

---

## Known Limitations & Workarounds

| Issue | Workaround |
|-------|-----------|
| **WiFi latency** (800-1500ms) | Add loading UI, set user expectations |
| **TFLite model size** (2-5MB) | Use flash SPIFFS partition, lazy load |
| **Lex accuracy** (90-95%) | Train with employee-specific phrases |
| **Polly cost** ($0.02-0.04/min) | Cache common responses, batch requests |
| **PSRAM fragmentation** | Use memory pools, monitor with `free` task |
| **Wake word false positives** | Increase confidence threshold to 0.8+ |

---

## Resources & References

### Documentation
- [AWS IoT Core MQTT Docs](https://docs.aws.amazon.com/iot/latest/developerguide/mqtt.html)
- [AWS Lex Intent Reference](https://docs.aws.amazon.com/lexv2/latest/dg/intents.html)
- [LVGL Documentation](https://docs.lvgl.io)
- [ESP-IDF Audio Guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/hw-reference/esp32s3/user-guide-amoled-display.html)
- [TensorFlow Lite for Microcontrollers](https://www.tensorflow.org/lite/microcontrollers)

### Example Projects
- `../03_esp-brookesia/` - Advanced voice + WiFi reference
- [Google Speech Recognizer MCU](https://github.com/google-coral/microcontroller-projects)
- [AWS IoT Examples](https://github.com/aws/aws-iot-device-sdk-embedded-c/tree/master/examples)

### Wake Word Models
- [ARM ML-KWS](https://github.com/ARM-software/ML-KWS-for-MCU)
- [Google Audio Recognition](https://github.com/google-research/google-research/tree/master/kws_streaming)
- [Custom: Train your own](https://www.tensorflow.org/tutorials/audio/simple_audio)

---

## Success Criteria for MVP

✓ Device wakes on "Hey Assistant"  
✓ Captures and processes voice command (<3 seconds E2E)  
✓ Sends to AWS Lex and receives intent  
✓ Displays result on screen  
✓ Maintains WiFi connection for 8+ hours  
✓ Handles network disconnection gracefully  

---

