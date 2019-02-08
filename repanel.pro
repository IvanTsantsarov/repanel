QT -= gui
QT += network

CONFIG += c++11 console
CONFIG -= app_bundle

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        main.cpp \
    logger.cpp \
    settings.cpp \
    pussy.cpp \
    httpserver/httpconnectionhandler.cpp \
    httpserver/httpconnectionhandlerpool.cpp \
    httpserver/httpcookie.cpp \
    httpserver/httpglobal.cpp \
    httpserver/httplistener.cpp \
    httpserver/httprequest.cpp \
    httpserver/httprequesthandler.cpp \
    httpserver/httpresponse.cpp \
    httpserver/httpsession.cpp \
    httpserver/httpsessionstore.cpp \
    httpserver/staticfilecontroller.cpp \
    os.cpp \
    process.cpp \
    manager.cpp \
    process_top.cpp \
    process_stream.cpp \
    channel.cpp \
    server_panel.cpp \
    server_stream.cpp

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    logger.h \
    settings.h \
    version.h \
    pussy.h \
    macros.h \
    QtWebApp/httpserver/httpconnectionhandler.h \
    QtWebApp/httpserver/httpconnectionhandlerpool.h \
    QtWebApp/httpserver/httpcookie.h \
    QtWebApp/httpserver/httpglobal.h \
    QtWebApp/httpserver/httplistener.h \
    QtWebApp/httpserver/httprequest.h \
    QtWebApp/httpserver/httprequesthandler.h \
    QtWebApp/httpserver/httpresponse.h \
    QtWebApp/httpserver/httpsession.h \
    QtWebApp/httpserver/httpsessionstore.h \
    QtWebApp/httpserver/staticfilecontroller.h \
    httpserver/httpconnectionhandler.h \
    httpserver/httpconnectionhandlerpool.h \
    httpserver/httpcookie.h \
    httpserver/httpglobal.h \
    httpserver/httplistener.h \
    httpserver/httprequest.h \
    httpserver/httprequesthandler.h \
    httpserver/httpresponse.h \
    httpserver/httpsession.h \
    httpserver/httpsessionstore.h \
    httpserver/staticfilecontroller.h \
    os.h \
    process.h \
    manager.h \
    process_top.h \
    process_stream.h \
    channel.h \
    server_panel.h \
    server_stream.h

RESOURCES += \
    resources.qrc

DISTFILES += \
    QtWebApp/httpserver/httpserver.pri \
    info.txt \
    trash.txt \
    res/samples/1.mp4 \
    res/samples/2.mp4
