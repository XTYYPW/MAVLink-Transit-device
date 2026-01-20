idf_component_register(SRCS "main.c"
                            "Dri/Dri_wifi.c"
                            "Dri/Dri_http.c"
                            "Dri/Dri_MAVLink_UART.c"
                            "Dri/Dri_UDP_MAVLink.c"
                            "Dri/Dri_nvs.c"
                            "App/App_wifi.c"
                            "App/App_OLED.c"
                            "APP/App_MAVLink.c"
                            "Int/Int_key.c"
                            "Int/Int_font.c"
                            "Int/Int_SH1106.c"

                           
                    INCLUDE_DIRS "."
                                 "Dri"
                                 "mavlink"
                                 "App"
                                 "Com"
                                 "Int"
                   REQUIRES 
                        driver               # 包含 GPIO, UART 等基础驱动
                        esp_driver_i2c       # IDF 5.x 推荐显式包含 I2C 驱动
                        esp_wifi             # Wi-Fi 支持
                        esp_http_server      # HTTP Server 支持
                        esp_event            # 事件循环
                        nvs_flash            # NVS 存储（通常 Wi-Fi 需要）
                        wifi_provisioning
                        )
