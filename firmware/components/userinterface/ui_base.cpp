/*
 * ui.cpp
 *
 *  Created on: Jan 5, 2024
 *      Author: flori
 */
 #include <ui.h>
 #include <interface.h>
 #include <esp_log.h>
 #include <freertos/idf_additions.h>
 #include <midi.h>
 #include <preset_handler.h>
 #include <flash.h>
 #include "config_local.h"
 #include <websocket.h>
 #include "message_handling.h"
 #include <adc.h>
 #include "animation.h"
 
 using namespace hardware;
 
 QueueHandle_t UI::eventQueue;
 QueueHandle_t UI::midiQueue;
 QueueHandle_t UI::configQueue = xQueueCreate(10, sizeof(std::vector<Segment> *));
 rgb_t	      UI::baseColor   = { 0, 50, 50 };
 
 interface::Event_t    UI::latestEvent;
 std::vector<Segment> *UI::latestConfigs;
 
 Preset *currentPreset;
 
 void UI::start() {
     ESP_LOGI("UI", "Start UI");
 
     eventQueue = Interface::eventQueue;
     midiQueue  = MIDI::midiQueue;
 
     // show boot animation
     Animation::bootAnimation();
 
     // show firmware version if in debug mode
     if (debugMode) {
         showVersion(FW_VERSION);
     }
 
     PresetHandler::init();
 
     UILoop();
 }
 
 void UI::UILoop() {
     // Start
     while (true) {
         LED::blackout();
 
         currentPreset = PresetHandler::getCurrentPreset();
 
         currentPreset->show();
 
         // recieve config events
         if (xQueueReceive(configQueue, &latestConfigs, (TickType_t)0) == pdPASS) {
             if (latestConfigs != nullptr) {
                 currentPreset->setSegments(*latestConfigs);
             } else {
                 ESP_LOGW("UI", "Received null pointer from configQueue, potential preset change notification.");
             }
         }
 
         // recieve sensor events
         if (xQueueReceive(eventQueue, &latestEvent, (TickType_t)5) == pdPASS) {
             static bool touched = false;
 
             switch (latestEvent.type) {
             case Event_t::BTN_RELEASED:
                 if (latestEvent.ID == 0) {
                     PresetHandler::presetUp();
                     MessageHandler::send_preset_and_bank_select(PresetHandler::getPresetIdx(), PresetHandler::getBankIdx());
                 } else {
                     PresetHandler::presetDown();
                     MessageHandler::send_preset_and_bank_select(PresetHandler::getPresetIdx(), PresetHandler::getBankIdx());
                 }
                 ESP_LOGI("UI", "Current preset ID = %d", PresetHandler::getPresetIdx());
                 ESP_LOGI("UI", "Current bank ID = %d", PresetHandler::getBankIdx());
                 break;
 
             case Event_t::BTN_HOLD:
                 if (latestEvent.ID == 0) {
                     // PresetHandler::bankUp();
                 } else {
                     // PresetHandler::bankDown();
                 }
                 ESP_LOGI("UI", "Current preset ID = %d", PresetHandler::getCurrentPreset()->getID());
                 break;
 
             case Event_t::HIT:
                 currentPreset->checkHit(latestEvent.position, latestEvent.force);
                 break;
 
             case Event_t::TOUCH_ON:
                 if (currentPreset->isChokeActive()) {
                     currentPreset->updateChoke(latestEvent.position, latestEvent.force);
                 } else if (!touched) {
                     currentPreset->checkHit(latestEvent.position, latestEvent.force);
                     touched = true;
                 }
                 break;
 
             case Event_t::TOUCH_OFF:
                 currentPreset->updateChoke(0, 0);
                 touched = false;
                 break;
 
             case Event_t::TRIGGER_ON:
                 currentPreset->sendTriggerOn(latestEvent.force);
                 break;
 
             default:
                 break;
             }
         }
 
         LED::flush();
     }
 }
 
 void UI::showVersion(int version) {
     LED::blackout();
     for (int i = 0; i < version; i++) {
         int space = i / 5;
         rgb_t betaColor = {64, 0, 0}; 
         LED::setPixel(LED::SIDE_BOTH, i + space, 30, isBetaVersion ? betaColor : baseColor);
     }
     LED::flush();
 
     vTaskDelay(2000);
 }
 