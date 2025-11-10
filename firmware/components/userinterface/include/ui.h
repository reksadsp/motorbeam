/*
 * ui.h
 *
 *  Created on: Jan 5, 2024
 *      Author: flori
 */

 #ifndef COMPONENTS_USERINTERFACE_INCLUDE_UI_H_
 #define COMPONENTS_USERINTERFACE_INCLUDE_UI_H_
 
 #include "event.h"
 #include <led.h>
 #include <preset.h>
 
 #define FW_VERSION 12
 static constexpr bool isBetaVersion = true;
 
 class UI {
     private:
     static QueueHandle_t eventQueue;
     static QueueHandle_t midiQueue;
     static QueueHandle_t configQueue;
 
     static interface::Event_t    latestEvent;
     static std::vector<Segment> *latestConfigs;
     static rgb_t		     baseColor;
 
     public:
     static void start();
     static void UILoop();
     static void bootAnimation();
 
     static void showVersion(int);
 
     static void setBaseColor(rgb_t newColor) {
         baseColor = newColor;
     }
 
     static float cosLED(float in);
 
     static QueueHandle_t getConfigQueueHandle() {
         return configQueue;
     }
 };
 
 #endif /* COMPONENTS_USERINTERFACE_INCLUDE_UI_H_ */
 