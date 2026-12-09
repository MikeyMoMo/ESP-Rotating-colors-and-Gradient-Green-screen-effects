/*============================================================================
  Utilities.ino  -  helper routines
  ----------------------------------------------------------------------------
  Sections, in order:
    A. Touch helper ......................... inBox()               (unused)
    B. "Punch-through" effects .............. punchRainbowShift(),
                                              punchImage(), punchImageMoving(),
                                              punchImageRotated()
    C. Colour helpers ....................... rainbowColorMode1/4(),
                                              buildRainbowTable(),
                                              rainbowLineColor(), contrastColor()
    D. Font loading ......................... safeLoadOFR_Font(),
                                              printFontError()
    E. WiFi and time ........................ startWiFiManager(),
                                              configModeCallback(),
                                              timeSyncCallback()
    F. Small drawing / text helpers ......... th(), drawRainbowLine(),
                                              getTextMetrics()
    G. Hourly animations .................... HourDance()
    H. Version, serial commands, settings ... printVers(), handleUserReq(),
                                              loadColorMode(), saveColorMode(),
                                              ShowHelpText()

  "PUNCH-THROUGH" (used a lot below):
    Text is drawn in yellow on a black sprite.  Then every pixel that is
    NOT black is replaced by a pixel from something else (a rainbow or a
    photo).  The result looks like the photo is seen through letter-shaped
    holes cut in black card.
  ==========================================================================*/


/*===========================================================================
  A. TOUCH HELPER
  ===========================================================================*/
///*****************************************************************************/
//bool inBox(int touchX, int touchY, int boxX, int boxY, int boxW, int boxH)
///*****************************************************************************/
//// True if the point (touchX, touchY) is inside the rectangle.
//// REVIEW: Not used - leftover from a touch-screen project.  Keep it if you
////         plan to add touch buttons, otherwise remove.
//{
//  // touch X and Y are the point to be tested to be in the box.
//  // box X and Y are the left and top of the area to be tested to be in.
//  // box W and H are the width and height of the area to be tested to be in.
//  return (touchX >= boxX && touchX <= (boxX + boxW) &&
//          touchY >= boxY && touchY <= (boxY + boxH));
//}
/*===========================================================================
  B. PUNCH-THROUGH EFFECTS
  ---------------------------------------------------------------------------
  REVIEW (speed): All four functions call readPixel() + drawPixel() for
  every pixel - about 40,000 pairs of function calls per line of text, per
  frame.  TFT_eSprite::getPointer() gives direct access to the pixel
  buffer, and a plain array loop over it is many times faster.
  REVIEW (looks): The text is anti-aliased - its edge pixels are dark
  yellow, fading into black.  "c != TFT_BLACK" treats a 5%-yellow edge
  pixel the same as a solid one, so the smooth edges are lost and the
  letters look slightly jagged.  For smoother letters, use the brightness
  of the yellow pixel as a mix amount: tft.alphaBlend(alpha, picColour,
  TFT_BLACK).
  ===========================================================================*/
/*****************************************************************************/
void punchRainbowShift(TFT_eSprite & spr, uint16_t *rainbowLine,
                       int lineWidth, int shiftOffset)
/*****************************************************************************/
// Fills the text in "spr" with a left-to-right rainbow.
//   rainbowLine - colour table (rainbowTable)
//   lineWidth   - number of colours in it (360)
//   shiftOffset - how far to slide the rainbow sideways (animation)
// The full 360 colours are stretched across the sprite width.
{
  static int hueIndex;   // REVIEW: does not need to be static.
  int w = spr.width();
  int h = spr.height();

  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      uint16_t c = spr.readPixel(x, y);
      if (c != TFT_BLACK) {
        // Map sprite X into rainbow table range, then add shift
        // (+ w keeps the number positive before scaling.)
        hueIndex = ((x - shiftOffset + w) * lineWidth) / w;
        spr.drawPixel(x, y, rainbowLine[hueIndex % lineWidth]);
      }
    }
  }
}
/*****************************************************************************/
void punchImageMoving(TFT_eSprite &sprText, TFT_eSprite &sprImage,
                      int xOffset, int yOffset)
/*****************************************************************************/
// Fills the text with the picture, shifted by xOffset/yOffset.  Changing
// the offsets a little each frame makes the picture glide behind the text.
// The "%" (remainder) wraps the picture around, so it repeats seamlessly.
{
  if ((xOffset == 0 && yOffset == 0) && (prevHour == tm->tm_hour)) return;

  for (int y = 0; y < sprText.height(); y++) {
    for (int x = 0; x < sprText.width(); x++) {
      uint16_t c = sprText.readPixel(x, y);
      if (c != TFT_BLACK) {
        // Apply offsets to create rotation/scroll effect
        int imgX = (x + xOffset) % sprImage.width();
        int imgY = (y + yOffset) % sprImage.height();
        uint16_t imgColor = sprImage.readPixel(imgX, imgY);
        sprText.drawPixel(x, y, imgColor);
      }
    }
  }
}

///*****************************************************************************/
//// This version blows up the middle to look more like rotation.
//// Fills the text with the picture rotated by "angle" (radians) around the
//// centre.
//// REVIEW: Not used.  Also, (negative number) % width is negative in C, so
////         for some pixels imgX/imgY < 0 and the "if" below skips them,
////         leaving yellow pixels in the text.  Wrap with
////         ((v % w) + w) % w  to keep it in range.
//void punchImageRotated(TFT_eSprite &sprText, TFT_eSprite &sprImage,
//                       float angle)
///*****************************************************************************/
//{
//  // Precompute sine/cosine for efficiency
//  float cosA = cos(angle);
//  float sinA = sin(angle);
//
//  // Center of the text sprite
//  int cx = sprText.width() / 2;
//  int cy = sprText.height() / 2;
//
//  // Center of the image sprite
//  int icx = sprImage.width() / 2;
//  int icy = sprImage.height() / 2;
//
//  for (int y = 0; y < sprText.height(); y++) {
//    for (int x = 0; x < sprText.width(); x++) {
//      uint16_t c = sprText.readPixel(x, y);
//      if (c != TFT_BLACK) {
//        // Translate coordinates to text center
//        int dx = x - cx;
//        int dy = y - cy;
//
//        // Apply rotation transform
//        int rx = (int)(dx * cosA - dy * sinA);
//        int ry = (int)(dx * sinA + dy * cosA);
//
//        // Map back to image coordinates
//        int imgX = (rx + icx) % sprImage.width();
//        int imgY = (ry + icy) % sprImage.height();
//
//        if (imgX >= 0 && imgY >= 0) {
//          uint16_t imgColor = sprImage.readPixel(imgX, imgY);
//          sprText.drawPixel(x, y, imgColor);
//        }
//      }
//    }
//  }
//}
/*===========================================================================
  C. COLOUR HELPERS
  ---------------------------------------------------------------------------
  How the rainbow is made: three sine waves, 120 degrees apart, one each for
  red, green and blue.  As "hue" goes 0 -> 359 the colour goes once round
  the colour wheel.  sin() gives -1..+1; *127+128 turns it into 1..255.
  ===========================================================================*/

/*****************************************************************************/
// Return rainbow color at given index+offset
uint16_t rainbowColorMode1(int index, int offset)  // Original rainbowColor
/*****************************************************************************/
// index  - which item (segment number, ring number...) - each step = 40 deg
// offset - animation offset in degrees
{
  int hue = (index * 40 + offset) % 360;
  // REVIEW: The formula below is identical to the one in
  //         buildRainbowTable(), so "return rainbowTable[hue];" gives the
  //         same colour without three sin() calls.  (Needs hue >= 0, which
  //         is true for every current caller.)
  return rainbowTable[hue];
  //  return tft.color565(
  //           (sin((hue + 0) * 3.14159 / 180) * 127 + 128),
  //           (sin((hue + 120) * 3.14159 / 180) * 127 + 128),
  //           (sin((hue + 240) * 3.14159 / 180) * 127 + 128)
  //         );
}

/*****************************************************************************/
// Calling this version paints 1 color per digit.
// Assign colors by (x,y) position instead of segment number
uint16_t rainbowColorMode4(int x, int y, int offset)  // washColor from CoPilot
/*****************************************************************************/
{
  // REVIEW (BUG): For hours 10-12 the first digit has x = -30, so
  //         x * 40 = -1200 and "hue" comes out NEGATIVE ("%" keeps the
  //         sign in C).  rainbowTable[negative] reads memory outside the
  //         table -> random colour, possible crash.  Fix:
  int hue = ((x * 40 + y * 20 + offset) % 360 + 360) % 360;
  //  int hue = (x * 40 + y * 20 + offset) % 360;
  return rainbowTable[hue];
  // REVIEW: Everything below is unreachable (after "return") - delete it.
  //  return tft.color565(
  //           (sin((hue + 0) * 3.14159 / 180) * 127 + 128),
  //           (sin((hue + 120) * 3.14159 / 180) * 127 + 128),
  //           (sin((hue + 240) * 3.14159 / 180) * 127 + 128)
  //         );
}

/*****************************************************************************/
void buildRainbowTable()  // The 360º version for a 360 pixel display
/*****************************************************************************/
// Called once in setup().  Stores the colour for every degree 0..359 in
// rainbowTable[] so drawing code can just look it up.
{
  for (int i = 0; i < RAINBOW_SIZE; i++) {
    rainbowTable[i] = tft.color565(
                        (sin((i + 0) * 3.14159 / 180) * 127 + 128),
                        (sin((i + 120) * 3.14159 / 180) * 127 + 128),
                        (sin((i + 240) * 3.14159 / 180) * 127 + 128)
                      );
  }
}

/* 3 routines for the T7 graph rainbow line */

///*****************************************************************************/
//// Build rainbow table scaled to display width
//void buildRainbowTable(int displayWidth)  // To be used on T7 XRate graph
///*****************************************************************************/
//{
//  for (int i = 0; i < displayWidth; i++) {
//    // Map pixel index [0..displayWidth-1] into [0..360)
//    float hue = (i * 360.0f) / displayWidth;
//
//    rainbowTable[i] = tft.color565(
//                        (sin((hue + 0)   * 3.14159 / 180) * 127 + 128),
//                        (sin((hue + 120) * 3.14159 / 180) * 127 + 128),
//                        (sin((hue + 240) * 3.14159 / 180) * 127 + 128)
//                      );
//  }
//
//}
//int rainbowOffset = 0;   // current animation offset
//int displayWidth = 240;  // your new display width
//
//void drawRainbowLine() {
//  for (int x = 0; x < displayWidth; x++) {
//    // Wrap around the rainbow table using modulo
//    int index = (x + rainbowOffset) % displayWidth;
//    tft.drawPixel(x, 0, rainbowTable[index]);  // draw at row 0, adjust as needed
//  }
//}
//
//void animateRainbow() {
//  rainbowOffset++;
//  if (rainbowOffset >= displayWidth) {
//    rainbowOffset = 0;   // wrap back to start
//  }
//  drawRainbowLine();
//}
//
//End T7 routines

///*****************************************************************************/
//// Return rainbow color for a given pixel
//uint16_t rainbowLineColor(int x, int offset)
///*****************************************************************************/
//// REVIEW: Not used (drawRainbowLine() does this with the table).
//{
//  // Spread rainbow across width by scaling x
//  int hue = ((x * 360) / tft.width() + offset) % 360;
//  return tft.color565(
//           (sin((hue + 0) * 3.14159 / 180) * 127 + 128),
//           (sin((hue + 120) * 3.14159 / 180) * 127 + 128),
//           (sin((hue + 240) * 3.14159 / 180) * 127 + 128)
//         );
//  //  return (tft.color565(offset, offset + x, x));
//}
///*****************************************************************************/
//// Return contrast color (180° phase shift)
//uint16_t contrastColor(int index, int offset)
///*****************************************************************************/
//// The colour on the opposite side of the colour wheel.
//// REVIEW: Not used.
//{
//  int hue = (index * 40 + offset + 180) % 360; // shifted by 180°
//  return rainbowTable[hue];
//  //  return tft.color565(
//  //           (sin((hue + 0) * 3.14159 / 180) * 127 + 128),
//  //           (sin((hue + 120) * 3.14159 / 180) * 127 + 128),
//  //           (sin((hue + 240) * 3.14159 / 180) * 127 + 128)
//  //         );
//}
/*===========================================================================
  D. FONT LOADING
  ===========================================================================*/

/*****************************************************************************/
/*
   Call it thus:
   safeLoadOFR_Font("EldoradoRomanTTF", EldoradoRomanTTF,
                sizeof(EldoradoRomanTTF), __LINE__, __func__);
*/
// Loads a TrueType font into OpenFontRender, but ONLY if it is not already
// the loaded font - so it is cheap to call every frame.
//   fontName - any label; used to recognise "same font as last time"
//   __LINE__ / __func__ - where it was called from, for error messages
// Returns true on success.
bool safeLoadOFR_Font(const char* fontName, const uint8_t* fontData,
                      size_t size, int line, const char* funcName)
/*****************************************************************************/
{
  static const char* lastFontName = nullptr;  // remember last loaded font

  // If the same font is requested again, skip reload
  if (lastFontName && strcmp(lastFontName, fontName) == 0) {
    // Optional: log that we skipped
    //    time(&UTC); workTime_t = UTC + iHomeOffset;
    //    tm = localtime(&workTime_t);
    // Serial.printf("%02i:%02i:%02i Font '%s' already loaded, "
    //               "skipping reload (called from %s: %d)\n",
    //               tm->tm_hour, tm->tm_min, tm->tm_sec,
    //               fontName, funcName, line);
    return true;
  }

  // REVIEW: unloadFont() does not throw C++ exceptions, so try/catch does
  //         nothing here.  A plain ofr.unloadFont(); is enough.
  int rc = 0;  // try {
  ofr.unloadFont();
  //  } catch (...) {
  //    Serial.println("unloadFont failed, continuing anyway...");
  //  }

  rc = ofr.loadFont(fontData, size);   // 0 = OK, anything else = error
  if (rc) {
    printFontError(fontName, rc, funcName, line);
    return false;
  }

  // Update the last loaded font name
  lastFontName = fontName;
  return true;
}

/*****************************************************************************/
void printFontError(const char* fontName, int rc, const char* func, int line)
/*****************************************************************************/
// Prints a readable font-load error on the serial monitor.
{
  Serial.printf("Render loadFont error for %s\n", fontName);
  // REVIEW: "line - 2" is odd - __LINE__ is already the line of the call.
  Serial.printf("In routine %s, near line %d\n", func, line - 2);
  Serial.printf("Error code %i\r\n", rc);
  // Optional: map known error codes to text
  // REVIEW: OpenFontRender returns FreeType error codes, where
  //         1 = cannot open resource, 2 = unknown file format,
  //         3 = invalid file format.  The texts below are guesses and do
  //         not match.  Printing the number is the reliable part.
  switch (rc) {
    case 1: Serial.println("Error: Cannot open font file."); break;
    case 2: Serial.println("Error: Unknown font file format."); break;
    case 3: Serial.println("Error: Invalid font file format."); break;
    // Add more codes as you discover them
    default: Serial.println("Error: Unknown font file code."); break;
  }
}
/*===========================================================================
  E. WIFI AND TIME
  ===========================================================================*/

/*****************************************************************************/
void startWiFiManager()
/***startWiFiManager**********************************************************/
// Connects to WiFi.  If the saved network fails, opens an access point
// called "ColorTest" (password "BigLittleClock").  Join it from a phone, a
// web page appears, pick your WiFi and enter its password.  If nothing
// happens within the timeout, the ESP32 reboots and tries again.
//
// REVIEW (BUG): autoConnect() is called TWICE.  The first call does all the
//         real work.  The callback that shows "Need SSID" on the screen is
//         only set up AFTER it, so the screen message never appears when
//         it is actually needed.  The second call is redundant (already
//         connected).  Suggested order:
//           setDebugOutput(false); setAPCallback(...); setTimeout(...);
//           if (!autoConnect(myPortalName, "BigLittleClock")) restart;
{

  //  wifiManager.resetSettings(); // wipe settings -- emergency use only.

  // REVIEW: The comment says 30 s but the value is 60 s.  Also note this
  //         is the PORTAL timeout - how long it waits for you to configure.
  wifiManager.setTimeout(60);  // 30 second connect timeout then reboot.
  wifiManager.disconnect();    // REVIEW: not needed before autoConnect().
  //  if (!wifiManager.autoConnect(myPortalName, "BigLittleClock")) {
  //    Serial.println(F("failed to connect and hit timeout"));
  //    //Reboot so we can try again.
  //#ifdef ESP32
  //    ESP.restart();
  //#else
  //    ESP.reset();
  //#endif
  //}
  // Set callback that gets called when connecting to previous WiFi fails,
  //  and enters Access Point mode
  wifiManager.setAPCallback(configModeCallback);

  //Fetches ssid and pass and tries to connect
  //If it does not connect it starts an access point with the specified name
  //here  "ESPWiFiMgr"
  //and goes into a blocking loop awaiting configuration
  wifiManager.setDebugOutput(false);  // Quieter on the Serial Monitor
  if (!wifiManager.autoConnect(myPortalName)) {
    Serial.println(F("Failed to connect and hit timeout."));
    //Reset and try again, or maybe put it to deep sleep
#ifdef ESP32
    ESP.restart();
#else
    ESP.reset();
#endif
  }
  // If you get here you have connected to the WiFi
  //  Serial.println(F("Now connected."));
}
/*****************************************************************************/
void configModeCallback (WiFiManager * myWiFiManager)
/*****************************************************************************/
// Called by WiFiManager when it opens the set-up access point.  Shows a
// red "Need SSID / Connect to / ColorTest" screen.
// REVIEW: At this point TFT_eSPI is still using its tiny built-in font and
//         top-left text datum, so the text is very small and starts at the
//         centre instead of being centred.  Add tft.setTextDatum(TC_DATUM)
//         and a bigger font (or use ofr, which is already loaded).
{
  Serial.println(F("Entered config mode..."));
  Serial.println(WiFi.softAPIP());
  //if you used auto generated SSID, print it
  Serial.println(myWiFiManager->getConfigPortalSSID());
  yPos = 10;
  tft.fillScreen(TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_RED);  // FG color, BG color
  tft.drawString("Need SSID", tft.width() / 2, yPos);
  tft.drawString("Connect to", tft.width() / 2, yPos + 43);
  tft.drawString(myPortalName, tft.width() / 2, yPos + 85);
}

/*****************************************************************************/
void timeSyncCallback(struct timeval * tv)
/*****************************************************************************/
// Called automatically every time SNTP sets the clock (at start-up, then
// about once a day).  Just logs it to the serial monitor.
// REVIEW: This runs in the network task, not in loop().  Writing the shared
//         global workTime_t from here can collide with loop() using it.
//         It is not needed anyway (loop() reads the time every frame) -
//         remove the time(&workTime_t) line.
{
  //  struct timeval {
  //   time_t      tv_sec;   // Number of whole seconds of elapsed time
  //   long int    tv_usec;  // Number of microseconds of rest of
  //                             elapsed time minus tv_sec.
  //                            Always less than one million
  //};
  Serial.println("\n----Time Sync Obtained-----");
  Serial.printf("Time sync at %u ms.\r\nUTC Epoch: ", millis());
  Serial.println(tv->tv_sec);
  Serial.println(ctime(&tv->tv_sec));
  //  time(&workTime_t);
}


/*===========================================================================
  F. SMALL DRAWING / TEXT HELPERS
  ===========================================================================*/

/*****************************************************************************/
String th(int theDate)
/*****************************************************************************/
// Ordinal suffix for a day of the month: 1st, 2nd, 3rd, 4th ... 11th,
// 12th, 13th ... 21st, 22nd, 23rd ... 31st.  (11-13 correctly get "th".)
{
  switch (theDate) {  // Make it English-like a little bit
    case 1: case 21: case 31: return "st"; break;
    case 2: case 22:          return "nd"; break;
    case 3: case 23:          return "rd"; break;
    default:                  return "th"; break;
  }
}

/*****************************************************************************/
void drawRainbowLine(int y, int offset)
/*****************************************************************************/
// Draws the 1-pixel rainbow divider across the full width at height y.
// The whole 360-degree rainbow is spread over the screen width; "offset"
// slides it sideways for animation.  Drawn into a sprite first, then sent
// to the screen in one go (no flicker).
{
  static int hueIndex;   // REVIEW: does not need to be static.

  for (int x = 0; x < tft.width(); x++) {
    hueIndex = ((x * 360) / tft.width() + offset) % 360;
    rainbow1LineSprite.drawPixel(x, 0, rainbowTable[hueIndex]);
  }
  rainbow1LineSprite.pushSprite(0, y);  // blast the sprite to tft
}

/*****************************************************************************/
// Helper function to measure text and return sprite metrics
TextMetrics getTextMetrics(const char *text, int fontSize,
                           int descenderPad)
/*****************************************************************************/
// Measures "text" in the currently loaded ofr font at "fontSize".
//   width          - pixels wide
//   height         - pixels tall + descenderPad (room for g, j, y tails)
//   baselineOffset - rough distance from baseline to bottom
{
  TextMetrics m;
  m.width  = ofr.getTextWidth(text, fontSize);
  m.height = ofr.getTextHeight(text, fontSize) + descenderPad;

  // Use "A" as a proxy for ascent to get baseline offset
  m.baselineOffset = m.height - ofr.getTextHeight("A", fontSize);

  return m;
}


/*===========================================================================
  G. HOURLY ANIMATIONS
  ---------------------------------------------------------------------------
  HourDance(n) plays animation n (0..15).  The clock is frozen while it
  runs (each takes a few seconds).  Most use "static int rainbowOffset"
  so the colours are a little different every time that dance plays.
  Every dance finishes by clearing the screen to black.
  Your own test notes about each dance are at the bottom of this file.
  ===========================================================================*/
// Original from CoP as modified by me.
///*****************************************************************************/
//void HourDance(int which)
///*****************************************************************************/
//{
//  //  static int whichDance = 0;                     // REVIEW: unused.
//  // REVIEW: A static is only initialised on the FIRST call, so this
//  //         remembers the datum from the first dance forever.  A plain
//  //         local (no "static") saves the CURRENT datum each time.
//  int prevDatum = tft.getTextDatum();
//
//  switch (which)
//  {
//    //------------------------------------------------------------------------
//    case 0:   // Screen flashes negative 4 times
//      {
//        Serial.println("0-HourDance: 4 Inversions");
//        tft.invertDisplay(true);  delay(200);
//        tft.invertDisplay(false); delay(200);
//        tft.invertDisplay(true);  delay(200);
//        tft.invertDisplay(false); delay(200);
//        tft.invertDisplay(true);  delay(200);
//        tft.invertDisplay(false); delay(200);
//        tft.invertDisplay(true);  delay(200);
//        tft.invertDisplay(false);
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 1:   // White outlines shrink to the centre, rainbow ones grow back
//      {
//        Serial.println("1-HourDance: Collapsing and reviving rectangles");
//        static int rainbowOffset = 0;
//        int w = tft.width();
//        int h = tft.height();
//        int step = 2;
//
//        doThis(3) {
//          // Collapse inward (plain white)
//          for (int i = 0; i < min(w, h) / 2; i += step) {
//            int x = i;
//            int y = i;
//            int rectW = w - 2 * i;
//            int rectH = h - 2 * i;
//
//            tft.drawRect(x, y, rectW, rectH, TFT_WHITE);
//            delay(3);
//          }
//
//          // Expand outward (rainbow colors)
//          for (int i = min(w, h) / 2; i >= 0; i -= step) {
//            int x = i;
//            int y = i;
//            int rectW = w - 2 * i;
//            int rectH = h - 2 * i;
//
//            // Use rainbowColor with index=i and offset=rainbowOffset
//            uint16_t color = rainbowColorMode1(i, rainbowOffset);
//            tft.drawRect(x, y, rectW, rectH, color);
//            delay(3);
//          }
//          // Advance offset so next hour shifts rainbow
//          rainbowOffset = (rainbowOffset + random(15)) % 360;
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 2:   // Rainbow rings ripple out from the centre
//      {
//        Serial.println("2-HourDance: Concentric Circles (Ripple Effect)");
//        int w = tft.width();
//        int h = tft.height();
//        int cx = w / 2;
//        int cy = h / 2;
//        // REVIEW: Your note says this "stops at small dimension".  The
//        //         corners are sqrt(240^2 + 160^2) = ~289 px from the centre,
//        //         but maxR is 240.  Use:  int maxR = sqrt(cx*cx + cy*cy) + 1;
//        int maxR = max(w, h) / 2;
//        static int rainbowOffset = 0;
//
//        doThis(3) {
//          // Ripple outward
//          for (int r = 0; r < maxR; r += 4) {
//            uint16_t color = rainbowColorMode1(r, rainbowOffset);
//            tft.drawCircle(cx, cy, r, color);
//            delay(10);
//          }
//          rainbowOffset = (rainbowOffset + random(20)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 3:   // Lines sweep in from all four corners
//      //      {
//      //        Serial.println("3-HourDance: Diagonal Sweep");
//      //        int w = tft.width();
//      //        int h = tft.height();
//      //        static int rainbowOffset = 0;
//      //
//      //        doThis(2) {
//      //          // Sweep diagonal lines across the screen
//      //          for (int i = 0; i < w + h; i += 6) {
//      //            uint16_t color = rainbowColorMode1, rainbowOffset);
//      //            tft.drawLine(0, i, i, 0, color);   // top-left sweep
//      //            bottom-right sweep
//      //            tft.drawLine(w, h - i, w - i, h, color);
//      //            delay(10);
//      //          }
//      //          rainbowOffset = (rainbowOffset + random(25)) % 360;
//      //          tft.fillScreen(TFT_BLACK);
//      //        }
//      //        break;
//      //      }
//      {
//        Serial.println("3-HourDance: Diagonal Sweep");
//        int w = tft.width();
//        int h = tft.height();
//        static int rainbowOffset = 0;
//
//        doThis(2) {
//          // Sweep diagonal lines across the screen
//          for (int i = 0; i < w + h; i += 6) {
//            uint16_t color = rainbowColorMode1(i, rainbowOffset);
//
//            // Original sweeps
//            tft.drawLine(0, i, i, 0, color);            // top-left sweep
//            tft.drawLine(w, h - i, w - i, h, color);    // bottom-right sweep
//
//            // Added opposite sweeps
//            tft.drawLine(w, i, w - i, 0, color);        // top-right sweep
//            tft.drawLine(0, h - i, i, h, color);        // bottom-left sweep
//
//            delay(10);
//          }
//          rainbowOffset = (rainbowOffset + random(25)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 4:   // Solid rainbow rectangles grow from the centre
//      {
//        Serial.println("4-HourDance: Expanding Filled Rectangles (Pulse)");
//        int w = tft.width();
//        int h = tft.height();
//        static int rainbowOffset = 0;
//
//        doThis(2) {
//          for (int i = min(w, h) / 2; i >= 0; i -= 4) {
//            uint16_t color = rainbowColorMode1(i, rainbowOffset);
//            tft.fillRect(i, i, w - 2 * i, h - 2 * i, color);
//            delay(15);
//          }
//          rainbowOffset = (rainbowOffset + random(30)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 5:   // One rainbow spiral winds out from the centre (10 turns)
//      {
//        Serial.println("5-HourDance: Spiral Sweep");
//        int w = tft.width();
//        int h = tft.height();
//        int cx = w / 2;
//        int cy = h / 2;
//        static int rainbowOffset = 0;
//
//        doThis(2) {
//          int prevX = cx;
//          int prevY = cy;
//          for (int angle = 0; angle < 3600; angle += 2) {   // finer steps
//            int r = angle / 15;                    // Radius growth
//            int x = cx + cos(angle * 3.14159 / 180) * r;
//            int y = cy + sin(angle * 3.14159 / 180) * r;
//            uint16_t color = rainbowColorMode1(angle, rainbowOffset);
//            tft.drawLine(prevX, prevY, x, y, color);       // connect points
//            prevX = x;
//            prevY = y;
//            delay(1);
//          }
//          rainbowOffset = (rainbowOffset + random(20)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 6:   // Thin rainbow bars wipe left to right
//      {
//        Serial.println("6-HourDance: Vertical Bars Pulse");
//        int w = tft.width();
//        int h = tft.height();
//        static int rainbowOffset = 0;
//
//        // REVIEW: Your note says it looks ugly and the colours should be
//        //         wider.  The index is x, which steps by 6, and
//        //         rainbowColorMode1 multiplies it by 40 - so each bar is 240
//        //         degrees round the colour wheel from its neighbour and the
//        //         colours clash.  Pass x / 6 (40 deg per bar) or x / 20 for
//        //         smooth, wider bands.
//        doThis(3) {
//          for (int x = 0; x < w; x += 6) {
//            uint16_t color = rainbowColorMode1(x, rainbowOffset);
//            tft.fillRect(x, 0, 6, h, color);
//            delay(10);
//          }
//          rainbowOffset = (rainbowOffset + random(25)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 7:   // Rainbow rays from the centre to the edges
//      {
//        Serial.println("7-HourDance: Starburst Lines");
//        int w = tft.width();
//        int h = tft.height();
//        int cx = w / 2;
//        int cy = h / 2;
//        static int rainbowOffset = 0;
//
//        doThis(2) {
//          for (int angle = 0; angle < 360; angle += 10) {
//            int x = cx + cos(angle * 3.14159 / 180) * cx;
//            int y = cy + sin(angle * 3.14159 / 180) * cy;
//            uint16_t color = rainbowColorMode1(angle, rainbowOffset);
//            tft.drawLine(cx, cy, x, y, color);
//            delay(5);
//          }
//          rainbowOffset = (rainbowOffset + random(30)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 8:   // Checkerboard of rainbow squares
//      {
//        Serial.println("8-HourDance: Checkerboard Flash");
//        int w = tft.width();
//        int h = tft.height();
//        int size = 20;
//        static int rainbowOffset = 0;
//
//        // REVIEW: Your note says the colours change too slowly - only 3
//        //         frames, offset moves 0..39 degrees between them.  A bigger
//        //         jump (e.g. +60) and more repeats would help.
//        doThis(3) {
//          for (int y = 0; y < h; y += size) {
//            for (int x = 0; x < w; x += size) {
//              uint16_t color = rainbowColorMode1(x + y, rainbowOffset);
//              if (((x / size) + (y / size)) % 2 == 0)
//                tft.fillRect(x, y, size, size, color);
//            }
//          }
//          delay(200);
//          //          tft.fillScreen(TFT_BLACK);
//          rainbowOffset = (rainbowOffset + random(40)) % 360;
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 9: {   // "BONG" fades red -> green -> blue
//        static int fade;
//        static uint16_t color;
//
//        tft.setTextDatum(MC_DATUM);   // REVIEW: affects tft text, not ofr.
//
//        Serial.println("9-HourDance: The Big Bong");
//
//        int h = tft.height();
//        int cy = h / 2;
//
//        safeLoadOFR_Font("BritanicBoldTTF", BritanicBoldTTF,
//                         sizeof(BritanicBoldTTF), __LINE__, __func__);
//        // REVIEW: At size 200, check ofr.getTextWidth("BONG") fits in 480 px.
//        //         Your note says "No text just boxes" - try a smaller size
//        //         first to see whether it is a size / cache problem.
//        ofr.setFontSize(200);
//        ofr.setDrawer(tft);           // Draw straight onto the screen.
//
//        int textH = ofr.getTextHeight("BONG", ofr.getFontSize());
//        int y = cy - textH / 2;       // Vertically centred.
//
//        // Fade loops
//        for (fade = 255; fade >= 0; fade -= 20) {
//          color = tft.color565(fade, 0, 0);
//          ofr.setFontColor(color);
//          ofr.setCursor(tft.width() / 2, y);
//          ofr.cprintf("BONG");
//          delay(50);
//        }
//        for (fade = 255; fade >= 0; fade -= 20) {
//          color = tft.color565(0, fade, 0);
//          ofr.setFontColor(color);
//          ofr.setCursor(tft.width() / 2, y);
//          ofr.cprintf("BONG");
//          delay(50);
//        }
//        for (fade = 255; fade >= 0; fade -= 20) {
//          color = tft.color565(0, 0, fade);
//          ofr.setFontColor(color);
//          ofr.setCursor(tft.width() / 2, y);
//          ofr.cprintf("BONG");
//          delay(50);
//        }
//
//        ofr.setDrawer(spriteDate);   // back to date display
//        tft.setTextDatum(prevDatum); // restore
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 10:   // Growing filled rainbow circles
//      {
//        Serial.println("10-HourDance: Fill with Circles");
//        int w = tft.width();
//        int h = tft.height();
//        int cx = w / 2;
//        int cy = h / 2;
//
//        // REVIEW: Goes to r = 320 but the corners are covered at ~289, so
//        //         the last few circles are wasted time (your "lasts too
//        //         long" note).
//        for (int r = 0; r < min(w, h); r += 8) {
//          uint16_t color = rainbowColorMode1(r, 0);
//          tft.fillCircle(cx, cy, r, color);
//          delay(20);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 11:   // Nested filled rainbow rectangles, outside -> in
//      {
//        Serial.println("11-HourDance: Fill with Boxes");
//        int w = tft.width();
//        int h = tft.height();
//
//        for (int i = 0; i < min(w, h) / 2; i += 8) {
//          uint16_t color = rainbowColorMode1(i, 0);
//          tft.fillRect(i, i, w - 2 * i, h - 2 * i, color);
//          delay(20);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 12:   // Two spiral arms, opposite each other
//      {
//        Serial.println("12-HourDance: Double Spiral");
//        int w = tft.width();
//        int h = tft.height();
//        int cx = w / 2;
//        int cy = h / 2;
//        static int rainbowOffset = 0;
//
//        // REVIEW: Your note says it stops too soon: at angle 3600, r = 180,
//        //         which only reaches the top/bottom edges (160) - not the
//        //         sides (240) or corners (289).  Use angle/12 (r = 300) to
//        //         reach the corners.
//        doThis(2) {
//          int prevX1 = cx, prevY1 = cy;
//          int prevX2 = cx, prevY2 = cy;
//
//          for (int angle = 0; angle < 3600; angle += 3) {
//            int r = angle / 20; // radius grows faster
//
//            // Spiral arm 1
//            int x1 = cx + cos(angle * 3.14159 / 180) * r;
//            int y1 = cy + sin(angle * 3.14159 / 180) * r;
//            uint16_t color1 = rainbowColorMode1(angle, rainbowOffset);
//            tft.drawLine(prevX1, prevY1, x1, y1, color1);
//            prevX1 = x1; prevY1 = y1;
//
//            // Spiral arm 2 (180° offset)
//            int x2 = cx + cos((angle + 180) * 3.14159 / 180) * r;
//            int y2 = cy + sin((angle + 180) * 3.14159 / 180) * r;
//            uint16_t color2 = rainbowColorMode1(angle + 180, rainbowOffset);
//            tft.drawLine(prevX2, prevY2, x2, y2, color2);
//            prevX2 = x2; prevY2 = y2;
//
//            delay(1);
//          }
//
//          rainbowOffset = (rainbowOffset + random(20)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 13:   // Random coloured dots
//      {
//        Serial.println("13-HourDance: Sparkle Field");
//        int w = tft.width();
//        int h = tft.height();
//        static int rainbowOffset = 0;
//
//        // REVIEW: "Needs more spots": 2000 dots on 153,600 pixels is ~1%.
//        //         The delay(2) per dot is what limits it (4 s per burst).
//        //         Drawing small fillCircle()s or removing the delay gives
//        //         far more sparkle in the same time.
//        doThis(2) {
//          for (int i = 0; i < 2000; i++) {   // number of sparkles per burst
//            int x = random(w);
//            int y = random(h);
//            uint16_t color = rainbowColorMode1(x + y, rainbowOffset);
//            tft.drawPixel(x, y, color);
//            delay(2);
//          }
//          delay(300);                       // let them twinkle briefly
//          //          tft.fillScreen(TFT_BLACK);        // clear for next burst
//          rainbowOffset = (rainbowOffset + random(40)) % 360;
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 14: {   // Rainbow wipe left to right
//        Serial.println("14-HourDance: Rainbow Wipe");
//        int w = tft.width();
//        int h = tft.height();
//        static int rainbowOffset = 0;
//
//        // REVIEW: Nearly the same as dance 6 (6-px bars, same clashing
//        //         colours) - which may be why you "missed it".  For one
//        //         smooth rainbow across the screen use
//        //           rainbowTable[(x * 360 / w + rainbowOffset) % 360]
//        doThis(2) {
//          // Sweep left to right
//          for (int x = 0; x < w; x += 6) {
//            uint16_t color = rainbowColorMode1(x, rainbowOffset);
//            tft.fillRect(x, 0, 6, h, color);
//            delay(5);
//          }
//          delay(300);  // pause to admire the full rainbow
//          //          tft.fillScreen(TFT_BLACK);  // clear for next run
//          rainbowOffset = (rainbowOffset + random(30)) % 360;
//        }
//        break;
//      }
//
//    //------------------------------------------------------------------------
//    case 15: {   // Horizontal rainbow stripes scroll through the colours
//        Serial.println("15-HourDance: Gradient Fade");
//        int w = tft.width();
//        int h = tft.height();
//        static int rainbowOffset = 0;
//
//        // REVIEW: rainbowColorMode1 multiplies the index by 40, so each
//        //         row is 40 degrees from the next and the rainbow repeats
//        //         every 9 rows - fine stripes, not a fade.  For a true
//        //         top-to-bottom gradient use
//        //           rainbowTable[(shift + y * 360 / h + rainbowOffset) % 360]
//        //         It "runs far too long" because it draws 320 rows x 24
//        //         shifts x 2 runs, with 3 sin() calls per row.
//        doThis(2) {
//          // Sweep hue across the screen gradually
//          for (int shift = 0; shift < 360; shift += 15) {
//            for (int y = 0; y < h; y++) {
//              // Each row gets a slightly different hue
//              uint16_t color = rainbowColorMode1(shift + y, rainbowOffset);
//              tft.drawFastHLine(0, y, w, color);
//            }
//            delay(20);  // smooth fade speed
//          }
//          rainbowOffset = (rainbowOffset + random(50)) % 360;
//          //          tft.fillScreen(TFT_BLACK);
//        }
//        break;
//      }
//    default: HourDance(0);  // Just in case...  Just in case!
//  }
//  tft.setTextDatum(prevDatum);   // Whatever it was!
//  tft.fillScreen(TFT_BLACK);     // Hide the bodies!  I was never here!!
//}
// Updated from Claude
/*****************************************************************************
  HourDance - short full-screen animations played on the hour.

  Every dance is TIME-BASED: it is given a duration and paced to fit it, and
  there is a hard stop (DANCE_MAX_MS) so nothing can run past ~5 seconds even
  if the display is slower than expected.

  0  4 inversions                 12 Double spiral
  1  Collapse / rainbow revive    13 Sparkle field
  2  Ripple rings out, then in    14 Rainbow curtain opens and closes
  3  Corner pinwheel              15 Scrolling gradient
  4  Pulsing rectangle bands      16 Bouncing paint balls          (new)
  5  Spiral                       17 Data rain                     (new)
  6  Rainbow bars + scroll        18 Plasma                        (new)
  7  Starburst colour wheel       19 Radar sweep                   (new)
  8  Checkerboard flash           20 Equalizer                     (new)
  9  BONG                         21 Fireworks                     (new)
  10 Target collapse + iris out   22 Rainbow worm                  (new)
  11 Tunnel

  This file does not use doThis() or rainbowColorMode1() - it has its own
  smooth hue table (dHue) - so it only needs: tft (TFT_eSPI), and for dance 9
  ofr, spriteDate, safeLoadOFR_Font() and BritanicBoldTTF as before.
*****************************************************************************/

#define NUM_HOUR_DANCES  23      // dances 0..22: call HourDance(random(NUM_HOUR_DANCES))
#define DANCE_MAX_MS     4700    // hard stop for any dance

static const float D2R = 0.017453293f;

// ---------------------------------------------------------------------------
//  Helpers
// ---------------------------------------------------------------------------
static uint16_t dHueTab[360];
static bool     dHueReady = false;
static uint32_t dTall = 0;       // start of the whole dance
static uint32_t dTph  = 0;       // start of the current phase

static void dBuildHueTab()
{
  for (int i = 0; i < 360; i++) {
    float   hh = i / 60.0f;
    int     s  = (int)hh;
    uint8_t t  = (uint8_t)(255 * (hh - s));
    uint8_t q  = 255 - t;
    uint8_t r, g, b;
    switch (s) {
      case 0:  r = 255; g = t;   b = 0;   break;
      case 1:  r = q;   g = 255; b = 0;   break;
      case 2:  r = 0;   g = 255; b = t;   break;
      case 3:  r = 0;   g = q;   b = 255; break;
      case 4:  r = t;   g = 0;   b = 255; break;
      default: r = 255; g = 0;   b = q;   break;
    }
    dHueTab[i] = tft.color565(r, g, b);
  }
  dHueReady = true;
}

static inline uint16_t dHue(int deg)          // smooth rainbow, any int accepted
{
  deg %= 360;
  if (deg < 0) deg += 360;
  return dHueTab[deg];
}

static inline void     dStart() {
  dTall = dTph = millis();
}
static inline void     dPhase() {
  dTph = millis();
}
static inline uint32_t dEl()    {
  return millis() - dTph;
}
static inline bool     dTimeLeft(uint32_t dur)
{
  return ((millis() - dTall) < DANCE_MAX_MS) && (dEl() < dur);
}

// How many of 'total' steps should be finished by now so that the effect
// spans 'dur' ms.  Returns -1 when the hard time limit has been reached.
static int dTarget(uint32_t dur, int total)
{
  if ((millis() - dTall) > DANCE_MAX_MS) return -1;
  uint32_t e = dEl();
  if (e >= dur) return total;
  return (int)(((uint64_t)e * total) / dur);
}

// PACED(N, DUR, i) { ... }  runs the body for i = 0..N-1, spread evenly over
// DUR milliseconds (waits if drawing is fast, catches up if it is slow).
#define PACED(N, DUR, I)                                                      \
  for (int _d = 0, _t = 0; _d < (N) && (_t = dTarget((DUR), (N))) >= 0;       \
       _d = _t)                                                               \
    if (_t == _d) delay(1);                                                   \
    else for (int I = _d; I < _t; I++)

static void dHold(uint32_t ms)
{
  uint32_t t0 = millis();
  while ((millis() - t0) < ms && (millis() - dTall) < DANCE_MAX_MS) delay(5);
}

// Strip of a corner triangle between "distance" a and b (pinwheel, dance 3)
static void dStrip(int x0, int y0, int sx, int sy, int a, int b, uint16_t c)
{
  tft.fillTriangle(x0 + sx * b, y0, x0, y0 + sy * b, x0 + sx * a, y0, c);
  tft.fillTriangle(x0, y0 + sy * b, x0, y0 + sy * a, x0 + sx * a, y0, c);
}

// Filled pie slice from the centre (dances 7, 19)
static void dWedge(int cx, int cy, float a0, float a1, int R, uint16_t c)
{
  float r0 = a0 * D2R, r1 = a1 * D2R;
  tft.fillTriangle(cx, cy,
                   cx + (int)lroundf(cosf(r0) * R), cy + (int)lroundf(sinf(r0) * R),
                   cx + (int)lroundf(cosf(r1) * R), cy + (int)lroundf(sinf(r1) * R), c);
}

// Area between an outer and an inner rectangle (dance 4)
static void dFrameBand(int ox, int oy, int ow, int oh,
                       int ix, int iy, int iw, int ih, uint16_t c)
{
  tft.fillRect(ox, oy, ow, iy - oy, c);                          // top
  tft.fillRect(ox, iy + ih, ow, (oy + oh) - (iy + ih), c);      // bottom
  tft.fillRect(ox, iy, ix - ox, ih, c);                          // left
  tft.fillRect(ix + iw, iy, (ox + ow) - (ix + iw), ih, c);      // right
}

// Rectangular ring of thickness t, 'in' pixels in from the screen edge (dance 11)
static void dRing(int in, int t, uint16_t c)
{
  int iw = tft.width()  - 2 * in;
  int ih = tft.height() - 2 * in;
  tft.fillRect(in, in, iw, t, c);
  tft.fillRect(in, in + ih - t, iw, t, c);
  if (ih - 2 * t > 0) {
    tft.fillRect(in, in + t, t, ih - 2 * t, c);
    tft.fillRect(in + iw - t, in + t, t, ih - 2 * t, c);
  }
}

// One firework spark (dance 21).  Same args => same pixels, so it can be erased.
static void dSpark(int bx, int by, int s, int sp, int k, int rad, uint16_t c)
{
  float a = s * 6.2831853f / sp;
  int   r = k * 4;
  tft.fillCircle(bx + (int)(cosf(a) * r), by + (int)(sinf(a) * r) + (k * k) / 30, rad, c);
}

// Zig-zag bolt through n points: a 1-pixel core line with a glow line either side.
// Drawing it again with black for both colours erases it exactly.
static void dBolt(const int *x, const int *y, int n, uint16_t core, uint16_t glow)
{
  for (int i = 1; i < n; i++) {
    tft.drawLine(x[i - 1] - 1, y[i - 1], x[i] - 1, y[i], glow);
    tft.drawLine(x[i - 1] + 1, y[i - 1], x[i] + 1, y[i], glow);
    tft.drawLine(x[i - 1],     y[i - 1], x[i],     y[i], core);
  }
}

/*****************************************************************************/
void HourDance(int which)
/*****************************************************************************/
{
  int prevDatum = tft.getTextDatum();      // a plain local: saves the CURRENT datum
  if (!dHueReady) dBuildHueTab();
  dStart();

  const int w   = tft.width();
  const int h   = tft.height();
  const int cx  = w / 2;
  const int cy  = h / 2;
  const int off = random(360);                                   // new colours every hour
  const int maxR = (int)sqrtf((float)cx * cx + (float)cy * cy) + 2;   // centre to corner

  switch (which)
  {
    //------------------------------------------------------------------------
    case 0:   // Screen flashes negative 4 times (1.6 s)
      {
        Serial.println("0-HourDance: 4 Inversions");
        for (int i = 0; i < 4; i++) {
          tft.invertDisplay(true);  delay(200);
          tft.invertDisplay(false); delay(200);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 1:   // White outlines shrink to the centre, rainbow ones grow back (3.8 s)
      {
        Serial.println("1-HourDance: Collapsing and reviving rectangles");
        const int N = min(w, h) / 4;                 // rings 2 px apart
        dPhase();
        PACED(N, 1500, i)
        tft.drawRect(2 * i, 2 * i, w - 4 * i, h - 4 * i, TFT_WHITE);
        dPhase();
        PACED(N, 2000, i) {
          int k = N - 1 - i;
          tft.drawRect(2 * k, 2 * k, w - 4 * k, h - 4 * k, dHue(k * 5 + off));
        }
        dHold(300);
        break;
      }

    //------------------------------------------------------------------------
    case 2:   // Rainbow rings ripple out to the CORNERS, then close back in (4 s)
      {
        Serial.println("2-HourDance: Concentric Circles (Ripple Effect)");
        const int N = maxR / 4 + 1;
        dPhase();
        PACED(N, 2400, i) {
          uint16_t c = dHue(i * 5 + off);
          tft.drawCircle(cx, cy, i * 4, c);
          tft.drawCircle(cx, cy, i * 4 + 1, c);
        }
        dPhase();
        PACED(N, 1600, i) {                         // erase from the outside in
          int k = N - 1 - i;
          tft.drawCircle(cx, cy, k * 4, TFT_BLACK);
          tft.drawCircle(cx, cy, k * 4 + 1, TFT_BLACK);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 3:   // Diagonal bands sweep in from all four corners (3.9 s)
      {
        Serial.println("3-HourDance: Corner pinwheel");
        const int step = 10;
        const int N = (w + h) / 2 / step + 1;
        dPhase();
        PACED(N, 3400, i) {
          int a = i * step, b = a + step + 1;
          uint16_t c = dHue(i * 360 / N + off);
          dStrip(0,     0,     1,  1, a, b, c);
          dStrip(w - 1, 0,    -1,  1, a, b, c);
          dStrip(0,     h - 1, 1, -1, a, b, c);
          dStrip(w - 1, h - 1, -1, -1, a, b, c);
        }
        dHold(500);
        break;
      }

    //------------------------------------------------------------------------
    case 4:   // Rainbow bands grow from the centre, then a second wave sweeps back in (3.8 s)
      {
        Serial.println("4-HourDance: Pulsing rectangle bands");
        const int N = 40;
        dPhase();
        PACED(N, 1900, i) {
          int k = i + 1;
          int ow = w * k / N, oh = h * k / N;
          int iw = w * i / N, ih = h * i / N;
          dFrameBand(cx - ow / 2, cy - oh / 2, ow, oh,
                     cx - iw / 2, cy - ih / 2, iw, ih, dHue(k * 9 + off));
        }
        dPhase();
        PACED(N, 1900, i) {
          int k = N - i;                            // N .. 1, outside in
          int ow = w * k / N, oh = h * k / N;
          int iw = w * (k - 1) / N, ih = h * (k - 1) / N;
          dFrameBand(cx - ow / 2, cy - oh / 2, ow, oh,
                     cx - iw / 2, cy - ih / 2, iw, ih, dHue(k * 9 + off + 180));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 5:   // Two rainbow spirals, 180 degrees apart, wind out to the corners (3.8 s)
      {
        Serial.println("5-HourDance: Spiral Sweep");
        const int K = 1440;                         // 2 degrees per step = 8 turns
        dPhase();
        PACED(K, 3800, k) {
          float a  = k * 2.0f * D2R;
          float r  = (float)k * maxR / K;
          int   dx = (int)(cosf(a) * r);
          int   dy = (int)(sinf(a) * r);
          tft.fillCircle(cx + dx, cy + dy, 5, dHue(k / 2 + off));
          tft.fillCircle(cx - dx, cy - dy, 5, dHue(k / 2 + 180 + off));   // the opposite arm
        }
        break;
      }

    //------------------------------------------------------------------------
    case 6:   // Wide rainbow bars wipe in, then the whole rainbow scrolls (4.2 s)
      {
        Serial.println("6-HourDance: Vertical Bars Pulse");
        const int NB = 40;                          // 40 bars x 9 degrees = one rainbow
        dPhase();
        PACED(NB, 1400, i)
        tft.fillRect(i * w / NB, 0, (i + 1) * w / NB - i * w / NB, h, dHue(i * 9 + off));
        dPhase();
        while (dTimeLeft(2800)) {
          int shift = (int)(dEl() * 360UL / 1000UL);
          for (int i = 0; i < NB; i++)
            tft.fillRect(i * w / NB, 0, (i + 1) * w / NB - i * w / NB, h,
                         dHue(i * 9 + off + shift));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 7:   // Rainbow colour wheel fans out from the centre, then spins (3.6 s)
      {
        Serial.println("7-HourDance: Starburst");
        const int NW = 72;                          // 5 degree wedges
        const int R  = maxR + 10;
        dPhase();
        PACED(NW, 2200, i)
        dWedge(cx, cy, i * 5.0f, i * 5.0f + 5.5f, R, dHue(i * 5 + off));
        dPhase();
        while (dTimeLeft(1400)) {
          int shift = (int)(dEl() * 360UL / 1400UL);
          for (int i = 0; i < NW; i++)
            dWedge(cx, cy, i * 5.0f, i * 5.0f + 5.5f, R, dHue(i * 5 + off + shift));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 8:   // Checkerboard that flips and changes colour every frame (3.6 s)
      {
        Serial.println("8-HourDance: Checkerboard Flash");
        const int size = 40;
        const int cols = (w + size - 1) / size;
        const int rows = (h + size - 1) / size;
        int frame = 0;
        dPhase();
        while (dTimeLeft(3600)) {
          for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++) {
              bool on = (((r + c + frame) & 1) == 0);
              tft.fillRect(c * size, r * size, size, size,
                           on ? dHue((c + r) * 30 + frame * 45 + off) : TFT_BLACK);
            }
          frame++;
          delay(150);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 9:   // "BONG" strikes red, green, blue and fades each time (3.6 s)
      {
        // Serial.println("9-HourDance: The Big Bong");
        // safeLoadOFR_Font("BritanicBoldTTF", BritanicBoldTTF,
        //                  sizeof(BritanicBoldTTF), __LINE__, __func__);
        // ofr.setDrawer(tft);                         // draw straight onto the screen
        //
        // // Shrink the font until "BONG" fits the screen width
        // int fs = 170;
        // ofr.setFontSize(fs);
        // while (fs > 30 && ofr.getTextWidth("BONG") > w - 20) {
        //   fs -= 10;
        //   ofr.setFontSize(fs);
        // }
        // int tw = ofr.getTextWidth("BONG");
        // int th = ofr.getTextHeight("BONG");
        // int y  = cy - th / 2;                       // vertically centred
        // int x0 = cx - tw / 2;
        //
        // dPhase();
        // while (dTimeLeft(3600)) {
        //   uint32_t e = dEl();
        //   int phase = (int)(e / 1200);              // 0 red, 1 green, 2 blue
        //   int fade  = 255 - (int)((e % 1200) * 255 / 1200);
        //   uint16_t col = (phase == 0) ? tft.color565(fade, 0, 0)
        //                  : (phase == 1) ? tft.color565(0, fade, 0)
        //                  : tft.color565(0, 0, fade);
        //   tft.fillRect(x0 - 10, y - 10, tw + 20, th + 20, TFT_BLACK);  // clear old frame
        //   ofr.setFontColor(col);
        //   ofr.setCursor(cx, y);
        //   ofr.cprintf("BONG");
        //   delay(40);
        // }
        // ofr.setDrawer(spriteDate);                  // back to date display
        // break;
        // Original 9
        static int fade;
        static uint16_t color;

        tft.setTextDatum(MC_DATUM);   // REVIEW: affects tft text, not ofr.

        Serial.println("9-HourDance: The Big Bong");

        int h = tft.height();
        int cy = h / 2;

        safeLoadOFR_Font("BritanicBoldTTF", BritanicBoldTTF,
                         sizeof(BritanicBoldTTF), __LINE__, __func__);
        // REVIEW: At size 200, check ofr.getTextWidth("BONG") fits in 480 px.
        //         Your note says "No text just boxes" - try a smaller size
        //         first to see whether it is a size / cache problem.
        ofr.setFontSize(200);
        ofr.setDrawer(tft);           // Draw straight onto the screen.

        int textH = ofr.getTextHeight("BONG", ofr.getFontSize());
        int y = cy - textH / 2;       // Vertically centred.

        // Fade loops
        for (fade = 255; fade >= 0; fade -= 20) {
          color = tft.color565(fade, 0, 0);
          ofr.setFontColor(color);
          ofr.setCursor(tft.width() / 2, y);
          ofr.cprintf("BONG");
          delay(50);
        }
        for (fade = 255; fade >= 0; fade -= 20) {
          color = tft.color565(0, fade, 0);
          ofr.setFontColor(color);
          ofr.setCursor(tft.width() / 2, y);
          ofr.cprintf("BONG");
          delay(50);
        }
        for (fade = 255; fade >= 0; fade -= 20) {
          color = tft.color565(0, 0, fade);
          ofr.setFontColor(color);
          ofr.setCursor(tft.width() / 2, y);
          ofr.cprintf("BONG");
          delay(50);
        }

        ofr.setDrawer(spriteDate);   // back to date display
        tft.setTextDatum(prevDatum); // restore
        break;
      }

    //------------------------------------------------------------------------
    case 10:  // Rainbow target collapses to the centre, then a black iris opens (3.8 s)
      {
        Serial.println("10-HourDance: Target collapse and iris");
        const int N = maxR / 8 + 1;
        dPhase();
        PACED(N, 2200, i) {                         // biggest disc first, so bands show
          int k = N - 1 - i;
          tft.fillCircle(cx, cy, k * 8, dHue(k * 10 + off));
        }
        dPhase();
        PACED(N, 1600, i)
        tft.fillCircle(cx, cy, i * 8, TFT_BLACK);
        break;
      }

    //------------------------------------------------------------------------
    case 11:  // Rainbow tunnel: boxes nest inward, then colour flows down the tunnel (4.2 s)
      {
        Serial.println("11-HourDance: Tunnel");
        const int T  = 8;
        const int NR = min(w, h) / 2 / T;
        dPhase();
        PACED(NR, 1200, i)
        dRing(i * T, T, dHue(i * 18 + off));
        dPhase();
        while (dTimeLeft(3000)) {
          int shift = (int)(dEl() * 360UL / 1000UL);
          for (int i = 0; i < NR; i++)
            dRing(i * T, T, dHue(i * 18 - shift + off));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 12:  // Two spiral arms that now reach the corners (3.9 s)
      {
        Serial.println("12-HourDance: Double Spiral");
        const int K = 900;                          // 2 degrees per step = 5 turns
        dPhase();
        PACED(K, 3900, k) {
          float a  = k * 2.0f * D2R;
          float r  = (float)k * maxR / K;
          int   dx = (int)(cosf(a) * r);
          int   dy = (int)(sinf(a) * r);
          tft.fillCircle(cx + dx, cy + dy, 5, dHue(k + off));
          tft.fillCircle(cx - dx, cy - dy, 5, dHue(k + 180 + off));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 13:  // Dense sparkle field (3.8 s)
      {
        Serial.println("13-HourDance: Sparkle Field");
        dPhase();
        while (dTimeLeft(3800)) {
          for (int n = 0; n < 12; n++) {
            uint16_t c = (random(8) == 0) ? TFT_WHITE : dHue(random(360));
            tft.fillCircle(random(w), random(h), random(1, 4), c);
          }
          delay(2);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 14:  // Smooth rainbow curtain opens from the centre, then closes from the edges (3.6 s)
      {
        Serial.println("14-HourDance: Rainbow Curtain");
        const int NB = 60;
        dPhase();
        PACED(NB / 2, 1600, i) {
          int bl = NB / 2 - 1 - i, br = NB / 2 + i;
          tft.fillRect(bl * w / NB, 0, (bl + 1) * w / NB - bl * w / NB, h, dHue(bl * 6 + off));
          tft.fillRect(br * w / NB, 0, (br + 1) * w / NB - br * w / NB, h, dHue(br * 6 + off));
        }
        dHold(400);
        dPhase();
        PACED(NB / 2, 1600, i) {
          int bl = i, br = NB - 1 - i;
          tft.fillRect(bl * w / NB, 0, (bl + 1) * w / NB - bl * w / NB, h, TFT_BLACK);
          tft.fillRect(br * w / NB, 0, (br + 1) * w / NB - br * w / NB, h, TFT_BLACK);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 15:  // True top-to-bottom gradient that scrolls (3.8 s)
      {
        Serial.println("15-HourDance: Gradient Scroll");
        const int BAND = 4;
        const int NB   = h / BAND;
        dPhase();
        while (dTimeLeft(3800)) {
          int shift = (int)(dEl() * 360UL / 1200UL);
          for (int b = 0; b < NB; b++)
            tft.fillRect(0, b * BAND, w, BAND, dHue(b * 360 / NB + shift + off));
        }
        break;
      }

    //------------------------------------------------------------------------
    case 16:  // Rainbow balls bounce around and paint the screen (4 s)
      {
        Serial.println("16-HourDance: Bouncing paint balls");
        const int NBALL = 5, BALLR = 12;
        float bx[NBALL], by[NBALL], vx[NBALL], vy[NBALL];
        for (int i = 0; i < NBALL; i++) {
          bx[i] = random(BALLR, w - BALLR);
          by[i] = random(BALLR, h - BALLR);
          vx[i] = random(30, 60) / 10.0f * (random(2) ? 1 : -1);
          vy[i] = random(30, 60) / 10.0f * (random(2) ? 1 : -1);
        }
        int frame = 0;
        dPhase();
        while (dTimeLeft(4000)) {
          for (int i = 0; i < NBALL; i++) {
            bx[i] += vx[i];
            by[i] += vy[i];
            if (bx[i] < BALLR)     {
              bx[i] = BALLR;
              vx[i] = -vx[i];
            }
            if (bx[i] > w - BALLR) {
              bx[i] = w - BALLR;
              vx[i] = -vx[i];
            }
            if (by[i] < BALLR)     {
              by[i] = BALLR;
              vy[i] = -vy[i];
            }
            if (by[i] > h - BALLR) {
              by[i] = h - BALLR;
              vy[i] = -vy[i];
            }
            tft.fillCircle((int)bx[i], (int)by[i], BALLR, dHue(frame * 3 + i * 72 + off));
          }
          frame++;
          delay(8);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 17:  // Green "data rain": continuous, every column at its own speed (4.2 s)
      {
        Serial.println("17-HourDance: Data rain");
        const int CW = 8, CH = 12;
        const int cols = min(w / CW, 64);
        int hy[64], tl[64], sp[64];
        const uint16_t HEAD = tft.color565(200, 255, 200);
        const uint16_t MID  = tft.color565(0, 220, 0);
        const uint16_t DIM  = tft.color565(0, 100, 0);
        tft.fillScreen(TFT_BLACK);
        for (int c = 0; c < cols; c++) {
          tl[c] = random(6, 18);                    // tail length in blocks
          sp[c] = random(55, 96);                   // % of frames this column moves
          hy[c] = CH * random(-6, h / CH + 8);      // heads spread over the whole screen at the start
          for (int q = 1; q < tl[c]; q++) {         // pre-draw each trail so rain is falling from frame 1
            int yy = hy[c] - q * CH;
            if (yy >= 0 && yy < h) tft.fillRect(c * CW, yy, CW - 1, CH - 1, (q < 3) ? MID : DIM);
          }
        }
        dPhase();
        while (dTimeLeft(4200)) {
          for (int c = 0; c < cols; c++) {
            if (random(100) >= sp[c]) continue;     // this column rests for a frame
            int x = c * CW;
            int y = hy[c];
            if (y >= 0 && y < h)                   tft.fillRect(x, y,          CW - 1, CH - 1, HEAD);
            if (y - CH >= 0 && y - CH < h)         tft.fillRect(x, y - CH,     CW - 1, CH - 1, MID);
            if (y - 3 * CH >= 0 && y - 3 * CH < h) tft.fillRect(x, y - 3 * CH, CW - 1, CH - 1, DIM);
            int ey = y - tl[c] * CH;                // erase the end of the tail
            if (ey >= 0 && ey < h)                 tft.fillRect(x, ey,         CW - 1, CH - 1, TFT_BLACK);
            hy[c] += CH;
            if (ey > h) {                           // trail fully gone: a new drop starts just above the top
              hy[c] = -CH * random(0, 8);
              tl[c] = random(6, 18);
              sp[c] = random(55, 96);
            }
          }
          delay(25);
        }
        break;
      }

    //------------------------------------------------------------------------
    //Plasma is a classic old-school demo effect, and this version is short because of two tricks.
    //
    //1. It's a coarse grid, not pixels. The screen is cut into 12×12 px cells (about 40×27 of them), and each cell gets one fillRect. That's roughly 1,000 draws per frame instead of 153,600 pixels, which is why it runs smoothly.
    //
    //2. Every cell gets one number from adding four sine waves. For the cell in column c and row r, v is the sum of:
    //
    //sinf(c*0.40 + t): vertical stripes that drift sideways.
    //sinf(r*0.50 - t*1.3): horizontal stripes that drift up and down.
    //sinf((c+r)*0.28 + t*0.7): diagonal stripes.
    //sinf(dist*0.45 - t*2): rings that expand from the centre, where dist is the cell's distance from the middle (sqrtf(dx*dx + dy*dy)).
    //
    //Each wave alone is a plain moving stripe pattern. Where crests line up, the sum is big, and where a crest meets a trough, it cancels. That interference is what produces the swirling, organic blobs. The four waves move at different speeds (1, 1.3, 0.7 and 2 times t), so the combined pattern doesn't visibly repeat.
    //
    //3. The sum picks a colour. v ranges from −4 to 4. Adding 4 and multiplying by 45 turns that into 0 to 360, a position on the colour wheel, and dHue() looks up the colour. Cells with similar sums get similar hues, so the colours blend smoothly.
    //
    //hs = dEl()/20 + off is added to the hue. It slowly rotates the whole palette (about 50° per second), so colours keep cycling, and off makes each hour start with different colours.
    //
    //Things to experiment with
    //
    //Cell size (CELL): 8 is finer but slower, and 16 is chunkier and faster.
    //Speed: change 0.0025 in t = dEl() * 0.0025f.
    //Stripe width: the small multipliers (0.40, 0.50, and so on) set it. Smaller numbers make wider, lazier blobs. The wavelength in cells is 2π divided by the number, so 0.40 gives about 16 cells, or about 190 px.
    //More colours at once: the sum of four unrelated waves clusters near the middle of its range, so the extremes are rare and you mostly see a slice of the wheel at any moment. Changing * 45.0f to * 70.0f spreads the colours across more of the wheel. It also makes the hue wrap around, which gives sharper banding.
    //Different shapes: delete a sinf(...) term or add a fifth. If you change the number of terms, adjust the (v + 4.0f) * 45.0f mapping. With three terms, v runs −3 to 3, so use (v + 3.0f) * 60.0f.
    //
    //The ring term is the one to play with first. Moving the centre (for example dx = c - cols * 0.3f) makes the rings come from a different spot, and it's a one-line change.
    case 18:  // Plasma (4.2 s)
      {
        Serial.println("18-HourDance: Plasma");
        const int CELL = 12;
        const int cols = (w + CELL - 1) / CELL;
        const int rows = (h + CELL - 1) / CELL;
        dPhase();
        while (dTimeLeft(4200)) {
          float t  = dEl() * 0.0025f;
          int   hs = (int)(dEl() / 20) + off;       // slow overall colour drift
          for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
              float dx = c - cols / 2.0f, dy = r - rows / 2.0f;
              float v = sinf(c * 0.40f + t) + sinf(r * 0.50f - t * 1.3f)
                        + sinf((c + r) * 0.28f + t * 0.7f)
                        + sinf(sqrtf(dx * dx + dy * dy) * 0.45f - t * 2.0f);
              tft.fillRect(c * CELL, r * CELL, CELL, CELL,
                           dHue((int)((v + 4.0f) * 45.0f) + hs));
            }
          }
        }
        break;
      }

    //------------------------------------------------------------------------
    case 19:  // Green radar sweep with a fading tail, two turns (4 s)
      {
        Serial.println("19-HourDance: Radar sweep");
        const int STEP = 6, TAIL = 6, FR = 120;     // 120 x 6 degrees = 2 turns
        const int R = maxR + 10;
        dPhase();
        PACED(FR, 4000, f) {
          float a = f * (float)STEP;
          dWedge(cx, cy, a - TAIL * STEP, a - TAIL * STEP + STEP + 0.5f, R, TFT_BLACK);
          for (int j = TAIL - 1; j >= 0; j--) {     // dimmest first so brighter overlaps
            int g = 255 - j * 220 / TAIL;
            dWedge(cx, cy, a - j * STEP, a - j * STEP + STEP + 0.5f, R, tft.color565(0, g, 0));
          }
        }
        break;
      }

    //------------------------------------------------------------------------
    case 20:  // Rainbow equalizer bars (4.2 s)
      {
        Serial.println("20-HourDance: Equalizer");
        const int NBAR = 24;
        const int bw = w / NBAR;
        int hgt[NBAR], tgt[NBAR];
        for (int i = 0; i < NBAR; i++) {
          hgt[i] = 0;
          tgt[i] = 0;
        }
        int frame = 0;
        dPhase();
        while (dTimeLeft(4200)) {
          if (frame % 6 == 0)
            for (int i = 0; i < NBAR; i++) tgt[i] = random(h / 8, h - 10);
          for (int i = 0; i < NBAR; i++) {
            int d = (tgt[i] - hgt[i]) / 3;
            if (d == 0 && tgt[i] != hgt[i]) d = (tgt[i] > hgt[i]) ? 1 : -1;
            int nh = hgt[i] + d;
            int x  = i * bw;
            if (nh > hgt[i])
              tft.fillRect(x, h - nh, bw - 3, nh - hgt[i], dHue(i * 15 + off));
            else if (nh < hgt[i])
              tft.fillRect(x, h - hgt[i], bw - 3, hgt[i] - nh, TFT_BLACK);
            hgt[i] = nh;
          }
          frame++;
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 21:  // Fireworks: up to 5 bursts at once, faster and more of them (about 4.3 s)
      {
        Serial.println("21-HourDance: Fireworks");
        const int MAXB = 5, SP = 24, KMAX = 22;
        int bx[MAXB], by[MAXB], bk[MAXB], bh[MAXB];     // bk = burst stage, 0 = slot idle
        for (int i = 0; i < MAXB; i++) bk[i] = 0;
        dPhase();
        while (dTimeLeft(4300)) {
          bool any = false;
          for (int i = 0; i < MAXB; i++) {
            if (bk[i] == 0) {                            // idle slot: maybe launch a new burst
              if (dTimeLeft(3400) && random(100) < 30) {
                bx[i] = random(70, w - 70);
                by[i] = random(60, h - 60);
                bh[i] = random(360);
                bk[i] = 1;
              } else {
                continue;
              }
            }
            any = true;
            int k = bk[i];
            for (int s = 0; s < SP; s++) {
              if (k <= KMAX) dSpark(bx[i], by[i], s, SP, k, 2, dHue(bh[i] + k * 4));   // new sparks
              if (k > 4)     dSpark(bx[i], by[i], s, SP, k - 4, 2, TFT_BLACK);         // erase the tail
            }
            if (k >= KMAX + 4) bk[i] = 0;                // tail fully erased: slot is free
            else               bk[i]++;
          }
          if (!any && !dTimeLeft(3400)) break;           // nothing left and no new launches
          delay(8);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 22:  // Two rainbow worms on different looping paths at the same time (4.2 s)
      {
        Serial.println("22-HourDance: Rainbow worms");
        const int L = 120;                          // body length in steps
        int wx[2][L], wy[2][L];
        for (int k = 0; k < 2; k++)
          for (int i = 0; i < L; i++) {
            wx[k][i] = -1000;
            wy[k][i] = -1000;
          }
        float t  = 0;
        float ph = random(628) / 100.0f;
        int   n  = 0;
        dPhase();
        while (dTimeLeft(4200)) {
          for (int sub = 0; sub < 3; sub++) {
            t += 0.016f;
            for (int k = 0; k < 2; k++) {
              int x, y;
              if (k == 0) {                         // worm 1: 3 across, 2 down
                x = cx + (int)((cx - 26) * sinf(3.0f * t + ph));
                y = cy + (int)((cy - 26) * sinf(2.0f * t));
              } else {                              // worm 2: 2 across, 3 down (crosses worm 1)
                x = cx + (int)((cx - 26) * sinf(2.0f * t + ph + 1.57f));
                y = cy + (int)((cy - 26) * sinf(3.0f * t));
              }
              int idx = n % L;
              if (wx[k][idx] > -1000) tft.fillCircle(wx[k][idx], wy[k][idx], 11, TFT_BLACK);  // tail end
              wx[k][idx] = x;
              wy[k][idx] = y;
              tft.fillCircle(x, y, 11, dHue(n * 2 + off + k * 180));                          // head
            }
            n++;
          }
          delay(25);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 23:  // Lightning: many quick strokes, 1-3 bolts at once, no sky flash (about 4 s)
      {
        Serial.println("23-HourDance: Lightning storm");
        const int MAXPT = 24, NB = 3, FK = 6;
        int px[NB][MAXPT], py[NB][MAXPT], pn[NB];       // main bolts
        int fx[NB][FK], fy[NB][FK];                     // one fork per bolt
        const uint16_t GLOW   = tft.color565(150, 180, 255);
        const uint16_t AFTER  = tft.color565(40, 60, 140);    // dim afterglow of the bolt
        const uint16_t AFTERG = tft.color565(15, 25, 70);
        tft.fillScreen(TFT_BLACK);                      // dark sky; bolts are erased by redrawing in black
        dPhase();
        while (dTimeLeft(3600)) {                       // no new stroke after 3.6 s
          int nb = random(1, NB + 1);                   // 1 to 3 bolts at the same moment
          for (int b = 0; b < nb; b++) {
            int n = 1;
            px[b][0] = random(30, w - 30);
            py[b][0] = 0;
            while (py[b][n - 1] < h && n < MAXPT) {
              px[b][n] = constrain(px[b][n - 1] + random(-35, 36), 10, w - 10);
              py[b][n] = py[b][n - 1] + random(18, 34);
              n++;
            }
            pn[b] = n;
            int dir = random(2) ? 1 : -1;               // fork from the middle of the bolt
            fx[b][0] = px[b][n / 2];
            fy[b][0] = py[b][n / 2];
            for (int i = 1; i < FK; i++) {
              fx[b][i] = constrain(fx[b][i - 1] + dir * random(5, 25), 0, w - 1);
              fy[b][i] = fy[b][i - 1] + random(10, 22);
            }
          }
          for (int b = 0; b < nb; b++) {                // strike
            dBolt(px[b], py[b], pn[b], TFT_WHITE, GLOW);
            dBolt(fx[b], fy[b], FK, GLOW, GLOW);
          }
          delay(90);
          for (int b = 0; b < nb; b++) {                // fade to a dim afterglow
            dBolt(px[b], py[b], pn[b], AFTER, AFTERG);
            dBolt(fx[b], fy[b], FK, AFTERG, AFTERG);
          }
          delay(50);
          for (int b = 0; b < nb; b++) {                // erase
            dBolt(px[b], py[b], pn[b], TFT_BLACK, TFT_BLACK);
            dBolt(fx[b], fy[b], FK, TFT_BLACK, TFT_BLACK);
          }
          delay(random(30, 140));                       // short gap, then the next stroke
        }
        break;
      }


    //------------------------------------------------------------------------
    case 24:  // Snowfall, with snow piling up along the bottom (4.2 s)
      {
        Serial.println("24-HourDance: Snowfall");
        const int NF = 90;
        int fx[NF], fy[NF], fv[NF];
        for (int i = 0; i < NF; i++) {
          fx[i] = random(w);
          fy[i] = random(-h, h);
          fv[i] = random(2, 6);                      // fall speed (bigger = closer)
        }
        const uint16_t FLAKE = tft.color565(220, 235, 255);
        dPhase();
        while (dTimeLeft(4200)) {
          int g = (int)(dEl() * 14UL / 4200UL);      // ground height grows to 14 px
          if (g > 0) tft.fillRect(0, h - g, w, g, TFT_WHITE);
          for (int i = 0; i < NF; i++) {
            int sz = fv[i] / 2;                      // 1..2 px radius
            if (fy[i] >= 0) tft.fillCircle(fx[i], fy[i], sz, TFT_BLACK);
            fy[i] += fv[i];
            fx[i] += random(-1, 2);                  // drift
            if (fy[i] > h - g - 3) {                 // landed: restart above the screen
              fy[i] = -random(0, 40);
              fx[i] = random(w);
            } else if (fy[i] >= 0) {
              tft.fillCircle(fx[i], fy[i], sz, FLAKE);
            }
          }
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 25:  // Kaleidoscope: every shape is mirrored into all four corners (4 s)
      {
        Serial.println("25-HourDance: Kaleidoscope");
        int n = 0;
        dPhase();
        while (dTimeLeft(4000)) {
          int x = random(8, cx), y = random(8, cy);
          int r = random(6, 26);
          uint16_t c = dHue(n * 7 + off);
          int kind = random(3);
          for (int m = 0; m < 4; m++) {
            int mx = (m & 1) ? (w - 1 - x) : x;
            int my = (m & 2) ? (h - 1 - y) : y;
            if (kind == 0)      tft.fillCircle(mx, my, r, c);
            else if (kind == 1) tft.fillRect(mx - r, my - r, 2 * r, 2 * r, c);
            else {
              tft.drawCircle(mx, my, r, c);
              tft.drawCircle(mx, my, r - 1, c);
              tft.drawCircle(mx, my, r - 2, c);
            }
          }
          n++;
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 26:  // Raindrops: ripples all the time, no pauses between groups (4.2 s)
      {
        Serial.println("26-HourDance: Raindrops");
        const int ND = 5;
        int dx[ND], dy[ND], dr[ND], dm[ND];
        for (int i = 0; i < ND; i++) {
          dx[i] = random(60, w - 60);
          dy[i] = random(50, h - 50);
          dr[i] = 7 * random(0, 14);                    // each drop starts at a different stage
          dm[i] = random(70, 111);                      // each drop's final radius
        }
        const uint16_t RC[3] = { tft.color565(210, 245, 255),    // bright
                                 tft.color565(60, 160, 255),     // mid
                                 tft.color565(20, 70, 160) };    // dim
        dPhase();
        while (dTimeLeft(4200)) {
          for (int i = 0; i < ND; i++) {
            dr[i] += 7;
            if (dr[i] > dm[i]) {                        // finished: wipe its last 3 rings...
              for (int j = 1; j <= 3; j++) {
                int rr = dr[i] - j * 7;
                if (rr > 0) tft.drawCircle(dx[i], dy[i], rr, TFT_BLACK);
              }
              dx[i] = random(60, w - 60);               // ...and start a new drop right away
              dy[i] = random(50, h - 50);
              dr[i] = 0;
              dm[i] = random(70, 111);
            }
            for (int j = 0; j < 4; j++) {               // j = 3 erases the oldest ring
              int rr = dr[i] - j * 7;
              if (rr > 0) tft.drawCircle(dx[i], dy[i], rr, (j < 3) ? RC[j] : TFT_BLACK);
            }
          }
          delay(30);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 27:  // Spirographs: the same shape repeated around the display (about 3.5 s)
      {
        Serial.println("27-HourDance: Spirograph");
        const int COLS = 4, ROWS = 2, NC = COLS * ROWS;   // 8 copies; change these for more or fewer
        const float KS[3] = { 5.0f, 7.0f, 3.0f };         // whole numbers close the curve
        const float DS[3] = { 1.4f, 1.8f, 1.2f };
        int pick = random(3);
        float k  = KS[pick];
        float dd = DS[pick];
        const int cw = w / COLS, ch = h / ROWS;           // one cell per copy
        float sc = (min(cw, ch) / 2 - 5) / ((k - 1.0f) + dd);
        int ox[NC], oy[NC], lx[NC], ly[NC];               // cell centres and last pen positions
        for (int m = 0; m < NC; m++) {
          ox[m] = (m % COLS) * cw + cw / 2;
          oy[m] = (m / COLS) * ch + ch / 2;
          lx[m] = ox[m] + (int)(sc * ((k - 1.0f) + dd));
          ly[m] = oy[m];
        }
        const int NP = 900;
        dPhase();
        PACED(NP, 3000, i) {
          float t = (i + 1) * 6.2831853f / NP;
          float x = (k - 1.0f) * cosf(t) + dd * cosf((k - 1.0f) * t);
          float y = (k - 1.0f) * sinf(t) - dd * sinf((k - 1.0f) * t);
          for (int m = 0; m < NC; m++) {
            int nx = ox[m] + (int)(sc * x);
            int ny = oy[m] + (int)(sc * y);
            uint16_t c = dHue(i * 720 / NP + m * 45 + off);   // each copy has its own colour shift
            tft.drawLine(lx[m], ly[m], nx, ny, c);
            tft.drawLine(lx[m] + 1, ly[m], nx + 1, ny, c);    // slightly thicker pen
            lx[m] = nx;
            ly[m] = ny;
          }
        }
        dHold(500);
        break;
      }

    //------------------------------------------------------------------------
    case 28:  // Coloured blocks fall and stack up (4.2 s)
      {
        Serial.println("28-HourDance: Falling blocks");
        const int BS = 24;
        const int cols = min(w / BS, 40);
        const int rowsMax = h / BS - 1;
        int colH[40];
        for (int i = 0; i < 40; i++) colH[i] = 0;
        const int NFALL = 8;
        int bc[NFALL], by[NFALL], bv[NFALL], bh[NFALL];
        for (int i = 0; i < NFALL; i++) {            // every falling block gets its own column
          bool ok;
          do {
            bc[i] = random(cols);
            ok = true;
            for (int j = 0; j < i; j++) if (bc[j] == bc[i]) ok = false;
          } while (!ok);
          by[i] = -BS * random(0, 12);
          bv[i] = random(6, 14);
          bh[i] = random(360);
        }
        dPhase();
        while (dTimeLeft(4200)) {
          for (int i = 0; i < NFALL; i++) {
            int x = bc[i] * BS;
            if (by[i] > -BS) tft.fillRect(x, by[i], BS - 1, BS - 1, TFT_BLACK);   // erase old spot
            by[i] += bv[i];
            int floorY = h - (colH[bc[i]] + 1) * BS;
            if (by[i] >= floorY) {                   // landed
              by[i] = floorY;
              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));
              if (colH[bc[i]] < rowsMax) colH[bc[i]]++;
              bool ok;
              int c;
              do {                                   // new block in a free column
                c = random(cols);
                ok = true;
                for (int j = 0; j < NFALL; j++) if (j != i && bc[j] == c) ok = false;
              } while (!ok);
              bc[i] = c;
              by[i] = -BS;
              bv[i] = random(6, 14);
              bh[i] = random(360);
            } else if (by[i] > -BS) {
              tft.fillRect(x, by[i], BS - 1, BS - 1, dHue(bh[i]));
            }
          }
          delay(20);
        }
        break;
      }

    //------------------------------------------------------------------------
    case 29:  // Northern-lights curtains ripple across the sky (4.2 s)
      {
        Serial.println("29-HourDance: Aurora");
        const int CWID = 4, SEG = 6;
        const int nc = min(w / CWID, 128);
        int oT[128], oE[128];                           // top and end of each column's last curtain
        for (int c = 0; c < 128; c++) { oT[c] = 0; oE[c] = 0; }
        tft.fillScreen(TFT_BLACK);                      // cleared ONCE; after that only changes are repainted
        dPhase();
        while (dTimeLeft(4200)) {
          float t = dEl() * 0.0015f;
          for (int c = 0; c < nc; c++) {
            int x = c * CWID;
            float s = sinf(c * 0.045f + t) + 0.6f * sinf(c * 0.11f - t * 1.7f)
                      + 0.4f * sinf(c * 0.021f + t * 0.6f);
            int top = cy - 40 + (int)(s * 45);
            int len = 96 + (int)(36 * sinf(c * 0.07f + t * 1.1f));
            int sh  = len / SEG;
            int end = top + sh * SEG;
            float m = 0.5f + 0.5f * sinf(c * 0.03f - t);   // 0 = green, 1 = violet
            // Black out only what the old curtain covered and the new one does not
            if (top > oT[c]) tft.fillRect(x, oT[c], CWID, min(top, oE[c]) - oT[c], TFT_BLACK);
            if (end < oE[c]) tft.fillRect(x, max(end, oT[c]), CWID, oE[c] - max(end, oT[c]), TFT_BLACK);
            for (int j = 0; j < SEG; j++) {
              float v = (j + 1) / (float)SEG;
              v = v * v;                             // dim at the top, bright at the lower edge
              tft.fillRect(x, top + j * sh, CWID, sh,
                           tft.color565((int)(v * m * 170),
                                        (int)(v * 255 * (1.0f - 0.4f * m)),
                                        (int)(v * (90 + 150 * m))));
            }
            oT[c] = top;
            oE[c] = end;
          }
        }
        break;
      }

    //------------------------------------------------------------------------
    case 30:  // Warp speed: stars are born right at the centre and streak outward (4.2 s)
      {
        Serial.println("30-HourDance: Warp speed");
        const int NS = 90;
        float sa[NS], sr[NS];
        int hx[NS], hy[NS], tx[NS], ty[NS];
        for (int i = 0; i < NS; i++) {
          sa[i] = random(628) / 100.0f;
          sr[i] = random(1, 140);                       // field starts populated, mostly near the centre
          hx[i] = tx[i] = cx + (int)(cosf(sa[i]) * sr[i]);
          hy[i] = ty[i] = cy + (int)(sinf(sa[i]) * sr[i]);
        }
        dPhase();
        while (dTimeLeft(4200)) {
          for (int i = 0; i < NS; i++) {
            tft.drawLine(tx[i], ty[i], hx[i], hy[i], TFT_BLACK);   // erase old streak
            tx[i] = hx[i];
            ty[i] = hy[i];
            sr[i] = sr[i] * 1.07f + 0.6f;                           // accelerate outward
            hx[i] = cx + (int)(cosf(sa[i]) * sr[i]);
            hy[i] = cy + (int)(sinf(sa[i]) * sr[i]);
            if (hx[i] < 0 || hx[i] >= w || hy[i] < 0 || hy[i] >= h) {   // off screen: new star at the centre
              sa[i] = random(628) / 100.0f;
              sr[i] = random(1, 6);
              hx[i] = tx[i] = cx + (int)(cosf(sa[i]) * sr[i]);
              hy[i] = ty[i] = cy + (int)(sinf(sa[i]) * sr[i]);
              continue;
            }
            int v = min(255, 150 + (int)(sr[i] * 0.8f));            // bright from the start
            uint16_t c = tft.color565(v, v, 255);
            tft.drawLine(tx[i], ty[i], hx[i], hy[i], c);
            if (sr[i] > 120) tft.drawLine(tx[i] + 1, ty[i], hx[i] + 1, hy[i], c);
          }
          delay(12);
        }
        break;
      }
    //------------------------------------------------------------------------
    case 31:  // Rainbow DNA double helix scrolling across the screen (3.8 s)
      {
        Serial.println("31-HourDance: DNA helix");
        const int SPX = 8;
        const int nx = min(w / SPX, 64);
        int ya[64], yb[64];
        for (int i = 0; i < 64; i++) {
          ya[i] = -1000;
          yb[i] = -1000;
        }
        const uint16_t RUNG = tft.color565(70, 70, 70);
        dPhase();
        while (dTimeLeft(3800)) {
          float t = dEl() * 0.003f;
          for (int i = 0; i < nx; i++) {
            int x = SPX / 2 + i * SPX;
            if (ya[i] > -1000) {                     // erase this column's old rung and beads
              tft.drawLine(x, ya[i], x, yb[i], TFT_BLACK);
              tft.fillCircle(x, ya[i], 3, TFT_BLACK);
              tft.fillCircle(x, yb[i], 3, TFT_BLACK);
            }
            float a = i * 0.22f + t;
            ya[i] = cy + (int)(100 * sinf(a));
            yb[i] = cy - (int)(100 * sinf(a));       // opposite strand
            tft.drawLine(x, ya[i], x, yb[i], RUNG);
            tft.fillCircle(x, ya[i], 3, dHue(i * 6 + off));
            tft.fillCircle(x, yb[i], 3, dHue(i * 6 + off + 180));
          }
          delay(5);
        }
        break;
      }
    default: HourDance(0);  // Just in case...  Just in case!
  }
  tft.setTextDatum(prevDatum);   // Whatever it was!
  tft.fillScreen(TFT_BLACK);     // Hide the bodies!  I was never here!!
}

/*===========================================================================
  H. VERSION, SERIAL COMMANDS AND SAVED SETTINGS
  ===========================================================================*/
/***************************************************************************/
void printVers()
/***************************************************************************/
// Works out the version number from the sketch folder name
// (".../Total_Gradient_Clock_PSRAM_v1.9/Utilities.ino" -> "1.9") and
// prints it with the compile date/time.
// REVIEW: This looks for "\" - Windows path separators.  On a Mac or Linux
//         the separator is "/", so sVer becomes "1.9/Utilities".  It also
//         breaks if a later folder name contains a "v".  A plain
//           #define SKETCH_VERSION "1.9"
//         in Definitions.h is simpler and can't go wrong.
{
  int lastDot, lastV;

  //  Serial.println(__FILENAME__);  // Same as __FILE__
  sTemp = String(__FILE__);
  // Get rid of the trailing .ino tab name. In this case, "\Utilities.ino"
  sTemp = sTemp.substring(0, sTemp.lastIndexOf("\\"));
  Serial.print("Running from: ");
  Serial.println(sTemp);

  sTemp = String(__FILE__);  // Start again for the version number.
  lastDot = sTemp.lastIndexOf(".");
  if (lastDot > -1) {                     // Found a dot.
    lastV = sTemp.lastIndexOf("v");       // Find start of version number
    if (lastV > -1) {                     // Found version number
      sVer = sTemp.substring(lastV + 1, lastDot);  // Get version number
      lastV = sVer.lastIndexOf("\\");
      if (lastV > -1) sVer = sVer.substring(0, lastV);
    } else {
      sVer = "0.00";  // Unknown version.
    }
  } else {
    sVer = "n/a";  // Something badly wrong here!
  }
  Serial.print("Version " + sVer + " ");
  Serial.println("Compiled on: " + String(__DATE__) +
                 " at " + String(__TIME__));
}
/*****************************************************************************/
void handleUserReq()
/*****************************************************************************/
// Reads one command from the serial monitor and acts on it.
// Format: first character = command, anything after it = argument.
//   R        reboot
//   H or ?   help
//   I        info (time, version, mode)
//   1        mode 1 - everything shimmers
//   2        mode 2 - only the rainbow line moves, white digits
//   3[x]     mode 3 - solid-colour digits; x = B C G R W Y (default Green)
//   4        mode 4 - colour by digit position
// Modes and the mode-3 colour are saved to flash and restored at boot.
{
  static char cUserReq;  //, prevCmd;
  static char inStr[chrBufSize];

  if (!Serial.available()) return;

  cUserReq = toupper(Serial.read());  // Read command character
  // REVIEW: If the serial monitor sends CR+LF, a lone '\r' gets here as a
  //         command and prints "not implemented".  Also skip '\r'.
  if (cUserReq == '\n' || cUserReq == '\r') return;  // was 0x0a
  Serial.print("Command char read: "); Serial.println(cUserReq);

  // Clear buffer and reset pointer.
  memset(inStr, 0, chrBufSize); inStrCt = 0;

  // Read the rest of the line.  The delay(20) gives the next character time
  // to arrive (at 115200 baud a character takes < 0.1 ms, so this is very
  // generous).
  // REVIEW: Relying on timing works, but reading until '\n' is the usual,
  //         more reliable way.
  while (Serial.available()) {
    inStr[inStrCt++] = Serial.read(); delay(20);
    if (inStrCt == chrBufSize) {
      Serial.println("Serial Input line too long. Ignored.");
      return;
    }
  }

  // if (inStrCt > 0) {
  //   Serial.printf(" %i characters read from input steam\r\n", inStrCt);
  //   Serial.print("Input: / "); Serial.print(inStr); Serial.println(" / ");
  // }

  time(&workTime_t);
  tm = localtime(&workTime_t);
  switch (cUserReq)
  {
    case 'R':
      ESP.restart();
      break;
    case 'H': case '?':
      // Show Help screen on H or ?
      Serial.println("Running from: "); Serial.println(__FILE__);
      Serial.print("Compiled on: "); Serial.print(__DATE__);
      // REVIEW (BUG): prints __DATE__ again - should be __TIME__.
      Serial.print(" at "); Serial.println(__TIME__);
      //      Serial.println("Help text to be added later.  Try typing I");
      // REVIEW: ShowHelpText() already exists - call it here.
      //      for (int temp = 0; temp < helpLines; temp++) {
      //        Serial.println(helpString[temp]);
      //      }
      ShowHelpText();
      break;

    // Show selected operational information.
    case 'I':
      Serial.println(); Serial.print(ctime(&workTime_t));
      // REVIEW (BUG): printf "%s" needs a C string, but sVer is an Arduino
      //         String object.  This prints garbage or can crash.  Use
      //         sVer.c_str().
      Serial.printf("Gradient Clock vers %s\r\n", sVer.c_str());
      Serial.printf("Display mode is %d\r\n", displayMode);
      Serial.println("Help text to be added later.");
      break;

    // All field shimmer.
    case '1':
      Serial.println("\r\n1 - Display mode set to 1 - Segment Shimmering");
      displayMode = DM_FULL_SHIMMER;
      saveColorMode(); break;
    // Only the rainbow line moves.
    case '2':
      Serial.println("\r\n2 - Display mode set to 2 - RL Only Shimmering");
      displayMode = DM_RL_SHIMMER;
      saveColorMode(); break;
    // Only the rainbow line moves.
    // (Comment above is a copy/paste slip - mode 4 is "whole digit".)
    case '4':
      Serial.println("\r\n4 - Display mode set to 4 - Wholedigit Shimmer");
      displayMode = DM_WHOLE_DIGIT;
      saveColorMode(); break;
    // Solid colour digits.  Optional second character picks the colour.
    case '3':
      Serial.println("\r\n3 - Display mode set to 3 - Single Color per digit");
      // Serial.println("Display mode 3 not implemented, defaulting to mode 1.");
      displayMode = DM_STATIC_DIGITS;
      mode3Color = TFT_GREEN; // default bright green

      if (inStrCt > 0) {
        char arg = toupper(inStr[0]);  // first extra char
        switch (arg) {
          case 'B':
            Serial.println("Mode 3 color set to TFT_BLUE");
            mode3Color = TFT_BLUE; break;
          case 'C':
            Serial.println("Mode 3 color set to TFT_CYAN");
            mode3Color = TFT_CYAN; break;
          case 'G':
            Serial.println("Mode 3 color set to TFT_GREEN");
            mode3Color = TFT_GREEN; break;
          case 'R':
            Serial.println("Mode 3 color set TFT_RED");
            mode3Color = TFT_RED; break;
          case 'W':
            Serial.println("Mode 3 color set to TFT_WHITE");
            mode3Color = TFT_WHITE; break;
          case 'Y':
            Serial.println("Mode 3 color set to TFT_YELLOW");
            mode3Color = TFT_YELLOW; break;
          // REVIEW: Plain "3" + Enter puts "\r" or "\n" in inStr[0], so it
          //         lands here and gives WHITE, not the green the help text
          //         promises.  Check for '\r' / '\n' / ' ' too.
          case '\r': break;
          case '\n': break;
          default:  // fallback
            Serial.println("Mode 3 color defaulted to TFT_WHITE");
            mode3Color = TFT_WHITE; break;
        }
      } else {
        Serial.println("Mode 3 default color set to White");
      }
      saveColorMode(); break;

    default:
      Serial.println("\r\nCommand / Mode not implemented.");
      ShowHelpText();
      break;
  }
  //  prevCmd = cUserReq;  // Remember the previous command in case of X
  // REVIEW: there is no X command; prevCmd is unused.
}
/*****************************************************************************/
void loadColorMode()
/*****************************************************************************/
// Reads the saved display mode and mode-3 colour from flash.
// "blc" is just the storage namespace name (a folder for our settings).
{
  prefs.begin("blc", true);    // namespace "blc", read-only
  // (Comment below is out of date - the default is 1, not 0.)
  displayMode = prefs.getInt("displayMode", 1);  // default to 0 if not set
  mode3Color = prefs.getUShort("mode3Color", TFT_GREEN);
  prefs.end();
  Serial.printf("Display mode set to %d\n", displayMode);
  Serial.printf("Mode 3 color set to 0x %04X\n", mode3Color);
}

/*****************************************************************************/
void saveColorMode()
/*****************************************************************************/
// Saves the current display mode and mode-3 colour to flash.
{
  Serial.printf("Saving Display mode %d\n", displayMode);
  Serial.printf("Saving Mode 3 color 0x %04X\n", mode3Color);
  prefs.begin("blc", false);   // namespace "blc", RW mode
  prefs.putInt("displayMode", displayMode);
  prefs.putUShort("mode3Color", mode3Color);
  prefs.end();
}

/*****************************************************************************/
void ShowHelpText()
/*****************************************************************************/
// Lists the serial commands.
// REVIEW: Missing "\r\n" after "Solid Green color per digit." (the next
//         line runs on), and modes 4, I, H and R are not listed.
{
  Serial.print("Enter one of the following mode settings: \r\n"
               "1  - All Shimmer\r\n"
               "2  - Only Rainbow line moves.\r\n"
               "3  - Solid Green color per digit."
               "3x - Solid color per digit, where x is: \r\n"
               "     B - Blue\r\n"
               "     C - Cyan\r\n"
               "     G - Green\r\n"
               "     R - Red\r\n"
               "     W - White\r\n"
               "     Y - Yellow\r\n");
  Serial.printf("Current display mode: %d\n", displayMode);
}
/*******************************************************************************************/
void spriteAllocFail(const char* msg)
/*******************************************************************************************/
{
  /*  To call me:
    if (spriteMoon.createSprite(200, 200) == nullptr) {
      spriteAllocFail("spriteMoon creation failed");
  */
  Serial.println();
  Serial.println("*** FATAL ERROR ***");
  Serial.println(msg);

  tft.fillScreen(TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_RED);
  tft.setTextDatum(MC_DATUM);

  tft.drawString("FATAL ERROR", tft.width() / 2, 40);
  tft.drawString(msg, tft.width() / 2, 80);

  while (1);
}
/*******************************************************************************************/
void debugTime()
/*******************************************************************************************/
{
  Serial.printf("%02i:%02i:%02i - ", tm->tm_hour, tm->tm_min, tm->tm_sec);
}
/*  ---- Your test notes on each HourDance (kept as-is) ----
  4 Inversions
  OK
  Collapsing and reviving rectangles
  OK
  Concentric Circles (Ripple Effect)
  Not big enough. Stops at small dimension
  Diagonal Sweep
  Should go from other angle, angled the other way
  maybe without wiping the previous until both are done
  Expanding Filled Rectangles (Pulse)
  OK but might go longer like the filled circles
  Spiral Sweep
  Add a second one at 180º
  Vertical Bars Pulse
  Kinda ugly.  Colors should be wider. Add horizontal strips, too.
  Starburst Lines
  Looks good but, is over too quickly.  Maybe draw multiple of each color
  Checkerboard Flash
  Colors change far too slowly
  The Big Bong
  No text just boxes
  Fill with Circles
  OK but lasts too long
  Fill with Boxes
  OK. Just short running
  Double Spiral
  Stops far too soon
  Sparkle Field
  Needs more spots
  Rainbow Wipe
  Missed it
  Gradient Fade
  Runs far too long and does not fade
*/
