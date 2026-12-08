// TFT_eSPI-instellingen voor de ESP32-2432S028R "Cheap Yellow Display" (CYD).
// Alleen voor de CYD. Kopieer dit bestand (als User_Setup.h) OVER  Documenten\Arduino\libraries\TFT_eSPI\User_Setup.h  heen.
// (Na een update van de TFT_eSPI-bibliotheek moet je dat opnieuw doen.)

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
