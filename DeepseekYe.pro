QT += core gui network printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

include($$PWD/components/components.pri) #组件
include($$PWD/Nanopb/Nanopb.pri)        #Nanopb protobuf

INCLUDEPATH += $$PWD/Nanopb             #Nanopb 头文件路径

#软件版本
VERSION = 1.0.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

#配置文件名
DEFINES += CONFIG_FILE_NAME=\\\"DeepseekConfig.bin\\\"

#工程所使用的模版;app表示是应用程序;lib则表明是库
TEMPLATE=app

#指定生成的应用程序放置的目录
DESTDIR         = $$PWD/output

#指定生成的应用程序名和图标
TARGET   = DeepseekYe

#复制OpenSSL运行时DLL到输出目录，解决TLS初始化失败问题
win32 {
    !exists($$DESTDIR\\libcrypto-1_1-x64.dll) {
    QMAKE_POST_LINK += copy /y $$shell_path($$PWD/OpenSSL/libcrypto-1_1-x64.dll) $$shell_path($$DESTDIR) & copy /y $$shell_path($$PWD/OpenSSL/libssl-1_1-x64.dll) $$shell_path($$DESTDIR)
    }
}

#临时文件存放位置
win32{
MOC_DIR         = $$PWD/build_windows/  #指定moc命令将含Q_OBJECT的头文件转换成标准.h文件的存放目录
RCC_DIR         = $$PWD/build_windows/  #指定rcc命令将.qrc文件转换成qrc_*.h文件的存放目录
UI_DIR          = $$PWD/build_windows/  #指定ui_*.h文件的存放目录
OBJECTS_DIR     = $$PWD/build_windows/  #指定目标文件(obj)的存放目录

}
else{
MOC_DIR         = $$PWD/build_buildroot/  #指定moc命令将含Q_OBJECT的头文件转换成标准.h文件的存放目录
RCC_DIR         = $$PWD/build_buildroot/  #指定rcc命令将.qrc文件转换成qrc_*.h文件的存放目录
UI_DIR          = $$PWD/build_buildroot/  #指定ui_*.h文件的存放目录
OBJECTS_DIR     = $$PWD/build_buildroot/  #指定目标文件(obj)的存放目录
}

SOURCES += main/main.cpp
