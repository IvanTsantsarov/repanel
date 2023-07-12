QT -= gui
QT += network qml

CONFIG += c++11 console
CONFIG -= app_bundle

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
#DEFINES += QT_DEPRECATED_WARNINGS
#DEFINES += OVERWRITE_SETTINGS

equals(QT_MAJOR_VERSION, 5){
    DEFINES += QT_OLD
    unix:QMAKE_CFLAGS_WARN_ON += -Wno-deprecated-copy
    unix:QMAKE_CXXFLAGS_WARN_ON += -Wno-deprecated-copy
}

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


CONFIG(debug, debug|release) {
    #DESTDIR = build_repanel_dbg
    #DEFINES += CONSOLE_READER
}

CONFIG(release, debug|release) {
    #DESTDIR = build_repanel_rel
    DEFINES += CONSOLE_READER
}

SOURCES += \
    console_reader.cpp \
    main.cpp \
    logger.cpp \
    settings.cpp \
    os.cpp \
    process.cpp \
    manager.cpp \
    process_stream.cpp \
    channel.cpp \
    server_panel.cpp \
    server_stream.cpp \
    client.cpp \
    tools.cpp \
    parser.cpp \
    uptime.cpp \
    channel_manager.cpp \
    unit_id.cpp \
    group.cpp \
    compress.cpp \
    unittest.cpp \
    server_http.cpp \  
    user_panel.cpp \
    manager_commands.cpp \
    system_info.cpp


# Default rules for deployment.
#qnx: target.path = /tmp/$${TARGET}/bin
#else: unix:!android: target.path = /$${TARGET}
#!isEmpty(target.path): INSTALLS += target

HEADERS += \
    console_reader.h \
    logger.h \
    settings.h \
    version.h \
    macros.h \
    os.h \
    process.h \
    manager.h \
    process_stream.h \
    channel.h \
    server_panel.h \
    server_stream.h \
    tools.h \
    client.h \
    macros.h \
    version.h \
    parser.h \
    uptime.h \
    channel_manager.h \
    unit_id.h \
    group.h \
    compress.h \
    unittest.h \
    server_http.h \ 
    onetimeflag.h \
    user_panel.h \
    exit_codes.h \
    system_info.h \
    retest/common_defs.h


RESOURCES += \
    resources.qrc

DISTFILES += \
    info.txt \
    trash.txt \
    res/samples/playlist.m3u \
    todo.txt \
    res/package.dbp \
    res/site.tar.gz
