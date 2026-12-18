// TFT_eSPI-instellingen voor de Pong Clock: CYD (ESP32-2432S028R) en LilyGO T-Deck / T-Deck Plus.
// Dit ene bestand werkt voor allebei: het kiest zelf aan de hand van het gekozen board (ESP32 of ESP32-S3).
// Kopieer dit bestand (als User_Setup.h) OVER  Documenten\Arduino\libraries\TFT_eSPI\User_Setup.h  heen.
// (Na een update van de TFT_eSPI-bibliotheek moet je dat opnieuw doen.)

#if defined(CONFIG_IDF_TARGET_ESP32S3)
// ---- LilyGO T-Deck / T-Deck Plus (ESP32-S3, ST7789 320x240) ----
// Pinnen volgens LilyGO (Setup210_LilyGo_T_Deck.h in github.com/Xinyuan-LilyGO/T-Deck)
#define USER_SETUP_INFO "LilyGO T-Deck"
#define ST7789_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define TFT_RGB_ORDER TFT_RGB   // Rood en blauw verwisseld? Maak hier TFT_BGR van.

#define TFT_MISO 38
#define TFT_MOSI 41
#define TFT_SCLK 40
#define TFT_CS   12
#define TFT_DC   11
#define TFT_RST  -1
#define TFT_BL   42
#define TFT_BACKLIGHT_ON HIGH

// NODIG op de ESP32-S3 met esp32-core 2.0.x: zonder deze regel schrijft TFT_eSPI naar een verkeerd
// SPI-adres (FSPI = 0 in de core) en loopt de T-Deck vast met een zwart scherm.
#define USE_FSPI_PORT

#define LOAD_GLCD

#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000

#else
// ---- CYD (ESP32-2432S028R) ----
#define USER_SETUP_INFO "CYD ESP32-2432S028R"

#define ILI9341_2_DRIVER        // CYD met 1 USB-poort. Kleuren/beeld verkeerd? Probeer ST7789_DRIVER of TFT_INVERSION_ON.
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   21
#define TFT_BACKLIGHT_ON HIGH

#define USE_HSPI_PORT           // scherm op HSPI, touch op VSPI

#define LOAD_GLCD

#define SPI_FREQUENCY       55000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000
#endif
