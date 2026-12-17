idf_component_register(SRCS
                            "ui_watertank.c" 
                          #  "iconfont_24.c" 
                          #   "lv_font_24.c" 
                         #     "lv_font_Chinese_24.c" 
                         #     "lv_font_dejavu_mono_14.c" 
                          #    "lv_font_Chinese_36.c" 
                              "ui_anim_gif.c"
                              "space.c"
          #                ${ANIM_FRAME_SOURCES}
                INCLUDE_DIRS  
                            "./include"
                       REQUIRES 
                                   esp_lcd 
                                   driver  
                                   lvgl  
                                   lv_proting
                                   esp_timer 
                                   esp_lcd_ili9488
                                   shared 
                                   sensor  
                                   button
                                   ec11  

                       )

# 注册组件之后，再GLOB追加动画帧，删掉 CONFIGURE_DEPENDS
file(GLOB ANIM_FRAME_SOURCES "frame/anim_*.c" 
                             "frame/light_*.c" 
                             "light/frame_*.c"
                             "space/space_*.c" 
                             "water/water_*.c" 
                             "lv_font/iconfont_24.c"
                             "lv_font/lv_font_24.c"
                             "lv_font/lv_font_Chinese_24.c"
                             "lv_font/lv_font_dejavu_mono_14.c"
                             "lv_font/lv_font_Chinese_36.c"
                             )
list(SORT ANIM_FRAME_SOURCES)
message(STATUS "ANIM_FRAME_SOURCES = ${ANIM_FRAME_SOURCES}")

# 追加到组件，不要在上面SRCS里再写${ANIM_FRAME_SOURCES}
target_sources(${COMPONENT_LIB} PRIVATE ${ANIM_FRAME_SOURCES})

#idf_component_register(学习CMakeLists.txt)
#    SRCS                # 源码文件列表，优先放业务、字体、核心c文件
#    INCLUDE_DIRS        # 对外暴露的头文件目录，别的组件可以#include
#    PRIV_INCLUDE_DIRS   # 私有头文件目录，仅本组件可用
#    REQUIRES            # 公共依赖，依赖的组件头文件会对外传递
#    PRIV_REQUIRES       # 私有依赖，只编译链接，不把头文件传给别的组件

