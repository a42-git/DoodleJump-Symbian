CONFIG += devsound_audio
TEMPLATE = app
VERSION = 1.0.0
TARGET = DoodleJump
QT += core gui opengl
CONFIG += mobility
MOBILITY += sensors systeminfo
SOURCES += main.cpp
HEADERS += engine.h benchmarkclock.h scenarios.h enemies.h dotnetrandom.h
HEADERS += gameaudio.h pcmixer.h audio_log.h pcm_bank.h audioqueue.h
contains(CONFIG, runtime_atlas) {
    RESOURCES += assets.qrc
} else {
    RESOURCES += assets_release.qrc
}
symbian {
    gameassets.sources = audio/classic.pak assets/offline_background.png
    gameassets.path = doodle_assets
    DEPLOYMENT += gameassets
} else {
    RESOURCES += audio.qrc
}
contains(CONFIG, silent_audio) {
    DEFINES += NO_GAME_AUDIO
} else:contains(CONFIG, devsound_audio) {
    DEFINES += DEVSOUND_AUDIO
    LIBS += -lmmfdevsound -lmmfserverbaseclasses
    HEADERS += devsoundworker.h
} else {
    QT += multimedia
}
symbian {
    LIBS += -lhal -leuser -lcone -lws32
    TARGET.UID3 = 0xA000F091
    TARGET.CAPABILITY = NONE
    TARGET.EPOCSTACKSIZE = 0x14000
    TARGET.EPOCHEAPSIZE = 0x20000 0x2000000
}

HEADERS += alphamenu.h
RESOURCES += menu.qrc
symbian {
    ICON = icon.svg
    DEPLOYMENT.display_name = Doodle Jump
}

RESOURCES += offline.qrc
HEADERS += offline_rects.h
contains(CONFIG, runtime_atlas) { DEFINES += DOODLE_RUNTIME_ATLAS }
