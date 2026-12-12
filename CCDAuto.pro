QT       += core gui charts
QT       += serialport
QT       += network
QT       += printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets printsupport

CONFIG += c++11
LIBS += -lcfitsio -lz -lsbig -lusb-1.0 -lgsl -lindiclient -lwcs -lASICamera2 -lEFWFilter

INCLUDEPATH += /usr/include/libsbig /usr/include/libindi /usr/include/libasi
#INCLUDEPATH += /usr/include/libsbig

#QMAKE_CXXFLAGS_RELEASE = $$replace(QMAKE_CXXFLAGS_RELEASE,"-Wstringop-truncation","-Wno-stringop-truncation")
QMAKE_CXXFLAGS_RELEASE += -Wno-stringop-truncation

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    aavsophotodialog.cpp \
    adjustfocuserdialog.cpp \
    analyzefocusdatadialog.cpp \
    asicamera.cpp \
    astrocalcs.cpp \
    astrometrywindow.cpp \
    autofocuscaldialog.cpp \
    autofocussettingsdialog.cpp \
    biasframesettingsdialog.cpp \
    calibrateimagesdialog.cpp \
    calibrateinstrumentselectordialog.cpp \
    camerasettingsdialog.cpp \
    correctimagefilesdialog.cpp \
    csbigcam.cpp \
    currentimagewindow.cpp \
    darkframesettingsdialog.cpp \
    dataplotwindow.cpp \
    ddwcontroller.cpp \
    definelistdialog.cpp \
    displayRoutines.cpp \
#    doRoutines.cpp \
    doRoutines1.cpp \
    doRoutines2.cpp \
    editacoutletnamesdialog.cpp \
    editinstrumentselectorportsdialog.cpp \
    executesingleframedialog.cpp \
    fitxy.cpp \
    flatframedialog.cpp \
    focuser.cpp \
    getgraphrangedialog.cpp \
    globals.cpp \
    guideframewindow.cpp \
    guidingprogressdialog.cpp \
    histogramplotwindow.cpp \
    imagearea.cpp \
    indiclient.cpp \
    initializeastrometrydialog.cpp \
    instrumentcontroller.cpp \
    main.cpp \
    mainwindow.cpp \
    mount.cpp \
    mychartview.cpp \
    objectlistdialog.cpp \
    observatorysettingsdialog.cpp \
    okaydialog.cpp \
    opencalibratedialog.cpp \
    photometryplotwindow.cpp \
    photometrysettingsdialog.cpp \
    photometrytransformsdialog.cpp \
    pickalignstardialog.cpp \
    progressdialog.cpp \
    qcustomplot.cpp \
    queryidialog.cpp \
    queryrdialog.cpp \
    querysdialog.cpp \
    robofocuser.cpp \
    sbig.cpp \
    seriessettingsdialog.cpp \
    setimageorientatoindialog.cpp \
    singlesettingsdialog.cpp \
    slewscopedialog.cpp \
    sortimagesdialog.cpp \
    spectracaldialog.cpp \
    spectraimagewindow.cpp \
    spectraobjectdialog.cpp \
    spectrasettingsdialog.cpp \
    stacksettingsdialog.cpp \
    standardfieldparmsdialog.cpp \
    sxpress.cpp \
    yesnodialog.cpp \
    zwoeaf.cpp

HEADERS += \
    aavsophotodialog.h \
    adjustfocuserdialog.h \
    analyzefocusdatadialog.h \
    asicamera.h \
    astrocalcs.h \
    astrometrywindow.h \
    autofocuscaldialog.h \
    autofocussettingsdialog.h \
    biasframesettingsdialog.h \
    calibrateimagesdialog.h \
    calibrateinstrumentselectordialog.h \
    camerasettingsdialog.h \
    correctimagefilesdialog.h \
    csbigcam.h \
    csbigimg.h \
    currentimagewindow.h \
    darkframesettingsdialog.h \
    dataplotwindow.h \
    ddwcontroller.h \
    definelistdialog.h \
    defines.h \
    doroutines.h \
    editacoutletnamesdialog.h \
    editinstrumentselectorportsdialog.h \
    executesingleframedialog.h \
    externs.h \
    fitsio.h \
    fitsio2.h \
    flatframedialog.h \
    focuser.h \
    getgraphrangedialog.h \
    guideframewindow.h \
    guidingprogressdialog.h \
    histogramplotwindow.h \
    imagearea.h \
    indiclient.h \
    initializeastrometrydialog.h \
    instrumentcontroller.h \
    longnam.h \
    mainwindow.h \
    mount.h \
    mychartview.h \
    objectlistdialog.h \
    observatorysettingsdialog.h \
    okaydialog.h \
    opencalibratedialog.h \
    photometryplotwindow.h \
    photometrysettingsdialog.h \
    photometrytransformsdialog.h \
    pickalignstardialog.h \
    progressdialog.h \
    qcustomplot.h \
    queryidialog.h \
    queryrdialog.h \
    querysdialog.h \
    robofocuser.h \
    seriessettingsdialog.h \
    setimageorientatoindialog.h \
    singlesettingsdialog.h \
    slewscopedialog.h \
    sortimagesdialog.h \
    spectracaldialog.h \
    spectraimagewindow.h \
    spectraobjectdialog.h \
    spectrasettingsdialog.h \
    stacksettingsdialog.h \
    standardfieldparmsdialog.h \
    sxpress.h \
    types.h \
    yesnodialog.h \
    zwoeaf.h

FORMS += \
    aavsophotodialog.ui \
    adjustfocuserdialog.ui \
    analyzefocusdatadialog.ui \
    astrometrywindow.ui \
    autofocuscaldialog.ui \
    autofocussettingsdialog.ui \
    biasframesettingsdialog.ui \
    calibrateimagesdialog.ui \
    calibrateinstrumentselectordialog.ui \
    camerasettingsdialog.ui \
    correctimagefilesdialog.ui \
    currentimagewindow.ui \
    darkframesettingsdialog.ui \
    dataplotwindow.ui \
    definelistdialog.ui \
    editacoutletnamesdialog.ui \
    editinstrumentselectorportsdialog.ui \
    executesingleframedialog.ui \
    flatframedialog.ui \
    getgraphrangedialog.ui \
    guideframewindow.ui \
    guidingprogressdialog.ui \
    histogramplotwindow.ui \
    initializeastrometrydialog.ui \
    mainwindow.ui \
    objectlistdialog.ui \
    observatorysettingsdialog.ui \
    okaydialog.ui \
    opencalibratedialog.ui \
    photometryplotwindow.ui \
    photometrysettingsdialog.ui \
    photometrytransformsdialog.ui \
    pickalignstardialog.ui \
    progressdialog.ui \
    queryidialog.ui \
    queryrdialog.ui \
    querysdialog.ui \
    seriessettingsdialog.ui \
    setimageorientatoindialog.ui \
    singlesettingsdialog.ui \
    slewscopedialog.ui \
    sortimagesdialog.ui \
    spectracaldialog.ui \
    spectraimagewindow.ui \
    spectraobjectdialog.ui \
    spectrasettingsdialog.ui \
    stacksettingsdialog.ui \
    standardfieldparmsdialog.ui \
    yesnodialog.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    sbig_properties.txt

win32:CONFIG(release, debug|release): LIBS += -L$$PWD/../../../../usr/lib/x86_64-linux-gnu/release/ -lgsl
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../../../usr/lib/x86_64-linux-gnu/debug/ -lgsl
#else:unix: LIBS += -L$$PWD/../../../../usr/lib/x86_64-linux-gnu/ -lgsl
else:unix: -lgsl

INCLUDEPATH += $$PWD/../../../../usr/lib/x86_64-linux-gnu
DEPENDPATH += $$PWD/../../../../usr/lib/x86_64-linux-gnu

win32:CONFIG(release, debug|release): LIBS += -L$$PWD/../../../../usr/lib/x86_64-linux-gnu/release/ -lgslcblas
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../../../usr/lib/x86_64-linux-gnu/debug/ -lgslcblas
#else:unix: LIBS += -L$$PWD/../../../../usr/lib/x86_64-linux-gnu/ -lgslcblas
else:unix: LIBS +=  -lgslcblas

INCLUDEPATH += $$PWD/../../../../usr/lib/x86_64-linux-gnu
DEPENDPATH += $$PWD/../../../../usr/lib/x86_64-linux-gnu

unix|win32: LIBS += -ludev

win32:CONFIG(release, debug|release): LIBS += -L$$PWD/../../Downloads/EAF_linux_mac_SDK_V1.4/lib/x64/ -lEAFFocuser
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../../Downloads/EAF_linux_mac_SDK_V1.4/lib/x64/ -lEAFFocuser
else:unix: LIBS += -L$$PWD/../../Downloads/EAF_linux_mac_SDK_V1.4/lib/x64/ -lEAFFocuser

INCLUDEPATH += $$PWD/../../Downloads/EAF_linux_mac_SDK_V1.4/include
DEPENDPATH += $$PWD/../../Downloads/EAF_linux_mac_SDK_V1.4/include
