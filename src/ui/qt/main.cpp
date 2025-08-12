#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDir>
#include <QCoreApplication>
#include <QStandardPaths>
#include "device_list_model.h"
#include "app_controller.h"

int main(int argc, char* argv[]) {
  QGuiApplication app(argc, argv);
  
  // Check if this is a dev build (using system Qt) or production build (bundled Qt)
  bool isDevBuild = false;
  
  // For dev builds, we don't need to set special paths since we're using system Qt
  // For production builds, we need to set paths to avoid conflicts
  if (!isDevBuild) {
    // Set Qt plugin path to avoid conflicts with system Qt
    QDir appDir(QCoreApplication::applicationDirPath());
    appDir.cdUp();
    
    // Set plugin paths relative to the app bundle
    QString pluginsPath = appDir.absolutePath() + "/PlugIns";
    QString frameworksPath = appDir.absolutePath() + "/Frameworks";
    
    // Add our plugin paths first to ensure they're found before system paths
    QCoreApplication::addLibraryPath(pluginsPath);
    QCoreApplication::addLibraryPath(frameworksPath);
    
    // Set Qt platform plugin path explicitly
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    
    // Set environment variables to avoid system Qt conflicts
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", pluginsPath.toLocal8Bit());
    qputenv("QT_PLUGIN_PATH", pluginsPath.toLocal8Bit());
  }
  
  QQmlApplicationEngine engine;

  auto model = new anyclick::DeviceListModel(&app);
  auto controller = new anyclick::AppController(model, &app);

  engine.rootContext()->setContextProperty("deviceListModel", model);
  engine.rootContext()->setContextProperty("appController", controller);
  engine.load(QUrl(QStringLiteral("qrc:/qt/qml/anyclick/main.qml")));
  if (engine.rootObjects().isEmpty()) return -1;
  return app.exec();
}


