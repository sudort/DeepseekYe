INCLUDEPATH += $$PWD
DEPENDPATH += $$PWD

include($$PWD/UI_mainwindow/UI_mainwindow.pri)       #主窗口
include($$PWD/UI_config/UI_config.pri)                #配置界面
include($$PWD/Driver_deepseek/Driver_deepseek.pri)    #Deepseek API驱动
include($$PWD/Driver_ProtoConfig/Driver_ProtoConfig.pri)  #ProtoBuf 配置组件

#QCustomPlot 曲线图组件
include($$PWD/Driver_qcustomplot/Driver_qcustomplot.pri)
