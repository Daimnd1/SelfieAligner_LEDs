TARGET = SelfieAligner_LEDs
CONFIG += c++14
QT += core widgets gui dbus

SOURCES += myapp.cpp myvision.cpp myengine.cpp ledcontrol.cpp main.cpp
HEADERS += myapp.h myvision.h myengine.h ledcontrol.h riolines.h pcf8574_led.hpp
DEFINES += 
DISTFILES += README.md tests/host_test.cpp

NXT_SDK = 3.1.0
AVATAR = avatar.png
MANIFEST = manifest.json
TRANSLATION = translation.json
LICENSE = license.txt

DEPLOYFILES += $$PWD/qtlogging.ini

include($(NXT_FRAMEWORK)/qmake/nxt_rio.pri)
