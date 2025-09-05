idf_component_register(SRCS "smart_crutch.c" "vibration_motor.c" "audio_alert.c"
                    INCLUDE_DIRS "."
                    REQUIRES hc-sr04 driver)