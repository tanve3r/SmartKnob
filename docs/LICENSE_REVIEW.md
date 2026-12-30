# License review before selling

Our own code has **no copyright notice yet**: it will be added once ownership is decided (item 3). The third-party code is almost all permissive (MIT, BSD, Apache 2.0). The items below need a decision or check before the final product is sold. This is an engineering review, not legal advice.

## Check before selling

| # | Item | Concern | What to do |
|---|---|---|---|
| 1 | **Fonts on the knob screen** (FreeSans, FreeSans Bold, FreeMono Bold, from M5GFX) | They are converted from [GNU FreeFont](https://www.gnu.org/software/freefont/license.html), which is GPL v3 with an exception for fonts embedded in *documents*. Adafruit ships the conversions with a BSD licence file, and it is not clear that the exception covers firmware | Ask legal, or switch to the DejaVu fonts already in M5GFX, which have a permissive licence (change in [ui_service.cpp](../firmware/dial/app_modules/application/ui_service/ui_service.cpp)) |
| 2 | **Name "SmartKnob"** | A well-known open-source project, [scottbez1/smartknob](https://github.com/scottbez1/smartknob), already uses it. Our code is not based on it, but buyers may confuse the two. The name shows in Bluetooth and on screens | Do a trademark search, or pick a different product name |
| 3 | **Who owns our code** | It was written with AI assistance. Copyright generally protects only the parts a person wrote, so later edits help but don't automatically cover the rest. The author's employment or contract terms also decide who owns it | Confirm the owner with legal, then add the notice to the file headers. Follow the owner's policy on AI-written code, and keep your own changes in separate commits as a record |
| 4 | **Open-source notices** | MIT, BSD and Apache 2.0 require their copyright and licence text to go with the product | Put a notices page in the manual or on the product web page, listing the items below |

## Inside the final product firmware

| Component | Licence | Notes |
|---|---|---|
| ESP-IDF 6.0, including FreeRTOS, lwIP, NimBLE, Mbed TLS, wpa_supplicant and Espressif's Wi-Fi/Bluetooth libraries | Mostly Apache 2.0, MIT and BSD | Mbed TLS offers Apache 2.0 **or** GPL: use Apache 2.0. Full list: Espressif's *Copyrights and Licenses* page in the ESP-IDF docs |
| [M5GFX](../firmware/third_party/M5GFX/LICENSE) (screen, knob only), with LovyanGFX code, TJpgDec, pngle, miniz and QR code | MIT and BSD | Its IPA and efont Japanese fonts have their own terms; the knob build does **not** include them (checked in the link map) |
| [esp-mqtt](../firmware/third_party/mqtt/LICENSE) (knob only) | Apache 2.0 | |
| [cJSON](../firmware/third_party/cjson/LICENSE) | MIT | |

## Laptop app

No third-party libraries. The dashboard icon in [ui.js](../app/js/ui.js) has the same shape as Google's Material "dashboard" icon (Apache 2.0): credit it or redraw it.

## Hardware and pictures

- **KiCad library symbols and footprints:** [CC BY-SA 4.0 with an exception](https://www.kicad.org/libraries/license/) that allows commercial designs. Only redistributing the libraries themselves carries conditions.
- **Concept picture** ([product-concept.png](images/final/product-concept.png)): AI-generated, for illustration only.

## Not part of the final product

- **Prototype:** Bosch's BME280 driver (BSD 3-clause; don't use Bosch's name for endorsement) and Adafruit's 5×7 font (BSD).
- **Arduino backup:** the Arduino ESP32 core is **LGPL 2.1**. If that version were ever sold, users must be able to relink it. Its libraries are MIT, BSD or Apache 2.0.
- **Development tools only:** KiCad (GPL), PyMuPDF (AGPL 3.0, used only to draw diagrams), manifold3d and matplotlib.

## Not licensing, but needed before selling in India

- Electrical safety certification (BIS) for a mains-connected product, and WPC equipment approval for Wi-Fi and Bluetooth.
- "Atomberg" and "M5Stack" are their owners' trademarks: use them only to say what the product works with.
