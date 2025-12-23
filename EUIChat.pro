TEMPLATE = app
TARGET = EUIChat

QT += core gui widgets

CONFIG += c++14

SOURCES += \
    eui/ehidpi.cpp \
    eui/estyle.cpp \
    eui/eelement.cpp \
    eui/elazyitem.cpp \
    eui/elazylistview.cpp \
    eui/etextlayout.cpp \
    src/eim/eim_style.cpp \
    src/eim/eim_history.cpp \
    src/eim/eim_element.cpp \
    src/eim/eim_message_element.cpp \
    src/eim/eim_lazy_list_view.cpp \
    src/eim/eim_day_label_item.cpp \
    src/chat_database.cpp \
    src/chat_message_builder.cpp \
    src/chat_timeline.cpp \
    src/chat_section.cpp \
    src/main.cpp

HEADERS += \
    eui/ehidpi.h \
    eui/estyle.h \
    eui/eelement.h \
    eui/elazyitem.h \
    eui/elazylistview.h \
    eui/etextlayout.h \
    src/eim/eim_style.h \
    src/eim/eim_history.h \
    src/eim/eim_element.h \
    src/eim/eim_message_element.h \
    src/eim/eim_lazy_list_view.h \
    src/eim/eim_day_label_item.h \
    src/chat_database.h \
    src/chat_message_builder.h \
    src/chat_timeline.h \
    src/chat_section.h

RESOURCES += \
    src/chat_demo.qrc

