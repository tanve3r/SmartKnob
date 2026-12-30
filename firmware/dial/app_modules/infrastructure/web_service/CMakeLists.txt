#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (WEB) Web Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Web Service
#*******************************************************************************

idf_component_register(SRCS "web_service.cpp" INCLUDE_DIRS "."
                       REQUIRES ota_service
                       PRIV_REQUIRES esp_http_server esp_hw_support freertos
                       EMBED_TXTFILES "web_page.html")
