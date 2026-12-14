TARGET = SelfiePcf8574Control
CONFIG += c++14
QT += core widgets gui dbus

SOURCES += main.cpp pcf8574control.cpp
HEADERS += pcf8574control.h pcf8574_led.hpp riolines.h

NXT_SDK = 2.1.0
AVATAR = avatar.png
MANIFEST = manifest.json
TRANSLATION = translation.json
LICENSE = license.txt
DEPLOYFILES += $$PWD/qtlogging.ini

include($(NXT_FRAMEWORK)/qmake/nxt_rio.pri)
