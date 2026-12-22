# IDS NXT vision app for the LED control.
# Open in IDS NXT Vision App Creator and build with the IDS NXT rio kit.
# Based on the IDS "Basic" example.

TARGET = SelfieLight
CONFIG += c++14
QT += core widgets gui dbus

SOURCES += main.cpp \
           lightapp.cpp \
           nxtdigitaloutput.cpp \
           ../src/light_config.cpp \
           ../src/software_pwm.cpp

HEADERS += lightapp.h \
           nxtdigitaloutput.h

INCLUDEPATH += ../src

# Change to the SDK version of your Vision App Creator
NXT_SDK = 2.1.0
AVATAR = avatar.png
MANIFEST = manifest.json
TRANSLATION = translation.json
LICENSE = license.txt

DEPLOYFILES += $$PWD/../config/selfie_light.ini \
               $$PWD/qtlogging.ini

include($(NXT_FRAMEWORK)/qmake/nxt_rio.pri)
