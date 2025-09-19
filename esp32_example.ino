/*
 * Nova Band ESP32 OLED Display Example
 * 
 * This example shows how to connect your ESP32 to the Nova Band Flask server
 * and display scrolling messages on an OLED display.
 * 
 * Hardware Requirements:
 * - ESP32 development board
 * - SSD1306 OLED display (128x64 or 128x32)
 * - WiFi connection
 * 
 * Libraries Required:
 * - WiFi (built-in)
 * - HTTPClient (built-in)
 * - ArduinoJson (install from Library Manager)
 * - Adafruit SSD1306 (install from Library Manager)
 * - Adafruit GFX (install from Library Manager)
 * 
 * Wiring:
 * OLED VCC -> 3.3V
 * OLED GND -> GND
 * OLED SCL -> GPIO 22
 * OLED SDA -> GPIO 21
 */

 #include <WiFi.h>
 #include <HTTPClient.h>
 #include <ArduinoJson.h>
 #include <Wire.h>
 #include <Adafruit_GFX.h>
 #include <Adafruit_SSD1306.h>
 
 // WiFi credentials
 const char* ssid = "ACTFIBERNET";
 const char* password = "act12345";
 
 // Nova Band server URL
 const char* serverURL = "http://192.168.0.102:5006/api/messages";
 
 // OLED display setup
 #define SCREEN_WIDTH 128
 #define SCREEN_HEIGHT 64
 #define OLED_RESET -1
 #define SCREEN_ADDRESS 0x3C
 
 Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
 
 // Font sizes and display settings
 #define LARGE_FONT_SIZE 1
 #define MEDIUM_FONT_SIZE 1
 #define SMALL_FONT_SIZE 1
 #define LINE_HEIGHT_LARGE 8
 #define LINE_HEIGHT_MEDIUM 8
 #define LINE_HEIGHT_SMALL 8
 
 // Message storage
 String messages[10];
 String messageAuthors[10];
 int messagePriorities[10];
 int messageCount = 0;
 int currentMessageIndex = 0;
 unsigned long lastUpdate = 0;
 unsigned long scrollPosition = 0;
 const unsigned long updateInterval = 30000; // 30 seconds
 const unsigned long scrollInterval = 50; // Faster scroll speed
 const unsigned long messageDisplayTime = 5000; // Time to display each message (5 seconds)
 
 // Scrolling variables
 int scrollOffset = 0;
 int maxScrollOffset = 0;
 bool isScrolling = false;
 unsigned long lastScrollTime = 0;
 const unsigned long scrollDelay = 30; // Milliseconds between scroll steps
 
 void setup() {
   Serial.begin(115200);
   
   // Initialize OLED display
   if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
     Serial.println(F("SSD1306 allocation failed"));
     for(;;);
   }
   
   display.clearDisplay();
   display.setTextSize(1);
   display.setTextColor(WHITE);
   display.setCursor(0, 0);
   display.println("Nova Band");
   display.println("Connecting...");
   display.display();
   
   // Connect to WiFi
   WiFi.begin(ssid, password);
   while (WiFi.status() != WL_CONNECTED) {
     delay(1000);
     Serial.println("Connecting to WiFi...");
   }
   
   Serial.println("Connected to WiFi");
   Serial.print("IP address: ");
   Serial.println(WiFi.localIP());
   
   // Display connection success
   display.clearDisplay();
   display.setCursor(0, 0);
   display.println("Nova Band");
   display.println("Connected!");
   display.println("IP: " + WiFi.localIP().toString());
   display.display();
   
   delay(2000);
   
   // Fetch initial messages
   fetchMessages();
 }
 
 void loop() {
   // Update messages periodically
   if (millis() - lastUpdate > updateInterval) {
     fetchMessages();
     lastUpdate = millis();
   }
   
   // Scroll through messages
   if (messageCount > 0) {
     displayMessage();
     
     // Move to next message after displaying for a while
     if (millis() - scrollPosition > messageDisplayTime) {
       currentMessageIndex = (currentMessageIndex + 1) % messageCount;
       scrollPosition = millis();
       scrollOffset = 0; // Reset scroll for new message
     }
   } else {
     displayNoMessages();
   }
   
   delay(scrollInterval);
 }
 
 void fetchMessages() {
   if (WiFi.status() != WL_CONNECTED) {
     Serial.println("WiFi not connected");
     return;
   }
   
   HTTPClient http;
   http.begin(serverURL);
   
   int httpCode = http.GET();
   
   if (httpCode > 0) {
     String payload = http.getString();
     Serial.println("Received messages:");
     Serial.println(payload);
     
     parseMessages(payload);
   } else {
     Serial.println("Error on HTTP request: " + String(httpCode));
   }
   
   http.end();
 }
 
 void parseMessages(String jsonData) {
   DynamicJsonDocument doc(2048);
   DeserializationError error = deserializeJson(doc, jsonData);
   
   if (error) {
     Serial.println("JSON parsing failed: " + String(error.c_str()));
     return;
   }
   
   JsonArray messageArray = doc.as<JsonArray>();
   messageCount = min((int)messageArray.size(), 10); // Limit to 10 messages
   
   for (int i = 0; i < messageCount; i++) {
     JsonObject message = messageArray[i];
     String content = message["content"];
     int priority = message["priority"];
     String author = message["author"];
     
     // Store clean message content without priority prefix
     messages[i] = content;
     messageAuthors[i] = author;
     messagePriorities[i] = priority;
     
     Serial.println("Message " + String(i) + ": " + content + " (Priority: " + String(priority) + ", Author: " + author + ")");
   }
   
   currentMessageIndex = 0;
 }
 
 void displayMessage() {
   if (currentMessageIndex >= messageCount) return;
   
   String message = messages[currentMessageIndex];
   String author = messageAuthors[currentMessageIndex];
   int priority = messagePriorities[currentMessageIndex];
   
   display.clearDisplay();
   
   // Calculate text dimensions for current message
   display.setTextSize(LARGE_FONT_SIZE);
   int textWidth = message.length() * 6; // Character width for size 1 font
   
   // Determine if we need to scroll
   if (textWidth > SCREEN_WIDTH) {
     isScrolling = true;
     maxScrollOffset = textWidth - SCREEN_WIDTH + 20; // Add padding
   } else {
     isScrolling = false;
     scrollOffset = 0;
   }
   
   // Display priority indicator with color coding
   display.setTextSize(SMALL_FONT_SIZE);
   String priorityText = "";
   if (priority == 3) {
     priorityText = "URGENT";
     display.setTextColor(WHITE);
   } else if (priority == 2) {
     priorityText = "HIGH";
     display.setTextColor(WHITE);
   } else {
     priorityText = "NORMAL";
     display.setTextColor(WHITE);
   }
   
   // Display priority at top left
   display.setCursor(2, 2);
   display.println(priorityText);
   
   // Display author at top right
   display.setTextSize(SMALL_FONT_SIZE);
   int authorWidth = author.length() * 6;
   display.setCursor(SCREEN_WIDTH - authorWidth - 2, 2);
   display.println(author);
   
   // Display main message with large font
   display.setTextSize(LARGE_FONT_SIZE);
   display.setTextColor(WHITE);
   
   if (isScrolling) {
     // Smooth horizontal scrolling for long messages
     int xPos = SCREEN_WIDTH - scrollOffset;
     display.setCursor(xPos, SCREEN_HEIGHT / 2 - 8);
     display.println(message);
     
     // Update scroll position smoothly
     if (millis() - lastScrollTime > scrollDelay) {
       scrollOffset++;
       if (scrollOffset > maxScrollOffset) {
         scrollOffset = 0;
       }
       lastScrollTime = millis();
     }
   } else {
     // Center short messages
     int centerX = (SCREEN_WIDTH - textWidth) / 2;
     if (centerX < 0) centerX = 0;
     display.setCursor(centerX, SCREEN_HEIGHT / 2 - 8);
     display.println(message);
   }
   
   // Display message counter at bottom left
   display.setTextSize(SMALL_FONT_SIZE);
   display.setCursor(2, SCREEN_HEIGHT - 10);
   display.println(String(currentMessageIndex + 1) + "/" + String(messageCount));
   
   // Display Nova Band logo at bottom right
   display.setCursor(SCREEN_WIDTH - 25, SCREEN_HEIGHT - 10);
   display.println("Nova");
   
   display.display();
 }
 
 void displayNoMessages() {
   display.clearDisplay();
   display.setTextSize(LARGE_FONT_SIZE);
   display.setTextColor(WHITE);
   
   // Center the "No messages" text
   String noMsgText = "No messages";
   int textWidth = noMsgText.length() * 6;
   int centerX = (SCREEN_WIDTH - textWidth) / 2;
   display.setCursor(centerX, SCREEN_HEIGHT / 2 - 8);
   display.println(noMsgText);
   
   display.setTextSize(MEDIUM_FONT_SIZE);
   String subText = "from Nova Band";
   textWidth = subText.length() * 6;
   centerX = (SCREEN_WIDTH - textWidth) / 2;
   display.setCursor(centerX, SCREEN_HEIGHT / 2 + 8);
   display.println(subText);
   
   display.display();
 }
 
 // Optional: Add buttons for manual refresh
 /*
 void checkButtons() {
   // Add button handling code here
   // Example: GPIO 0 for refresh button
   if (digitalRead(0) == LOW) {
     fetchMessages();
     delay(200); // Debounce
   }
 }
 */
 